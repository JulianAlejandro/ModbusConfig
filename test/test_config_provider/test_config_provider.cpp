#include <unity.h>

#include <cstring>

#include "core/ModbusConfigProvider.h"

namespace {

ModbusConfig makeConfig(uint8_t unitId) {
    ModbusConfig cfg;
    cfg.unitId = unitId;
    cfg.rtu.baudrate = 9600;
    cfg.tcp.port = 502;
    return cfg;
}

ConfigRequirements rtuRequirements() {
    ConfigRequirements req;
    req.rtu = true;
    req.tcp = false;
    return req;
}

struct FakeSource : IConfigSource {
    const char* sourceName;
    ConfigOrigin sourceOrigin;
    bool ok;
    ModbusConfig config;
    int loadCount;

    FakeSource(const char* name, ConfigOrigin origin, bool loadOk, const ModbusConfig& cfg)
        : sourceName(name), sourceOrigin(origin), ok(loadOk), config(cfg), loadCount(0) {}

    const char* name() const override { return sourceName; }
    ConfigOrigin origin() const override { return sourceOrigin; }

    ConfigSourceResult load() override {
        loadCount++;

        ConfigSourceResult result;
        result.ok = ok;
        result.config = config;

        if (!ok) {
            std::strncpy(result.message, "source failed", sizeof(result.message) - 1);
            result.message[sizeof(result.message) - 1] = '\0';
        }

        return result;
    }
};

struct FakeStore : IConfigStore {
    bool loadOk;
    bool saveOk;
    ModbusConfig stored;
    int loadCount;
    int saveCount;

    FakeStore(bool loadOk_, bool saveOk_, const ModbusConfig& stored_)
        : loadOk(loadOk_), saveOk(saveOk_), stored(stored_), loadCount(0), saveCount(0) {}

    bool load(ModbusConfig& out, char* error, size_t errorLen) override {
        loadCount++;

        if (!loadOk) {
            if (error != nullptr && errorLen > 0) {
                std::strncpy(error, "store load failed", errorLen - 1);
                error[errorLen - 1] = '\0';
            }
            return false;
        }

        out = stored;
        return true;
    }

    bool save(const ModbusConfig& cfg) override {
        saveCount++;
        stored = cfg;
        return saveOk;
    }
};

struct FakeValidator : IConfigValidator {
    bool rejectAll;
    uint8_t rejectUnitId;
    int callCount;

    explicit FakeValidator(bool rejectAll_ = false, uint8_t rejectUnitId_ = 0)
        : rejectAll(rejectAll_), rejectUnitId(rejectUnitId_), callCount(0) {}

    bool validate(const ModbusConfig& cfg,
                  const ConfigRequirements&,
                  char* error,
                  size_t errorLen) override {
        callCount++;

        if (rejectAll || cfg.unitId == rejectUnitId) {
            if (error != nullptr && errorLen > 0) {
                std::strncpy(error, "invalid config", errorLen - 1);
                error[errorLen - 1] = '\0';
            }
            return false;
        }

        return true;
    }
};

}  // namespace

void setUp(void) {}

void tearDown(void) {}

void test_source_has_priority_and_is_persisted(void) {
    FakeStore store(false, true, makeConfig(0));
    FakeValidator validator;
    FakeSource sd("SD", ConfigOrigin::Sd, true, makeConfig(5));

    ModbusConfigProvider provider(store, validator, makeConfig(9), rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&sd));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Sd), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(5, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(1, sd.loadCount);
    TEST_ASSERT_EQUAL_INT(0, store.loadCount);
    TEST_ASSERT_EQUAL_INT(1, store.saveCount);
}

void test_first_source_failure_uses_second_source(void) {
    FakeStore store(false, true, makeConfig(0));
    FakeValidator validator;
    FakeSource first("first", ConfigOrigin::Sd, false, makeConfig(0));
    FakeSource second("second", ConfigOrigin::Web, true, makeConfig(7));

    ModbusConfigProvider provider(store, validator, makeConfig(9), rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&first));
    TEST_ASSERT_TRUE(provider.addSource(&second));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Web), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(7, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(1, first.loadCount);
    TEST_ASSERT_EQUAL_INT(1, second.loadCount);
}

void test_source_rejected_by_validator_falls_back(void) {
    FakeStore store(false, true, makeConfig(0));
    FakeValidator validator(false, 99);
    FakeSource rejected("rejected", ConfigOrigin::Sd, true, makeConfig(99));
    FakeSource accepted("accepted", ConfigOrigin::Web, true, makeConfig(8));

    ModbusConfigProvider provider(store, validator, makeConfig(9), rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&rejected));
    TEST_ASSERT_TRUE(provider.addSource(&accepted));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Web), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(8, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(1, rejected.loadCount);
    TEST_ASSERT_EQUAL_INT(1, accepted.loadCount);
    TEST_ASSERT_EQUAL_INT(2, validator.callCount);
}

void test_eeprom_used_when_sources_fail(void) {
    FakeStore store(true, true, makeConfig(4));
    FakeValidator validator;
    FakeSource source("SD", ConfigOrigin::Sd, false, makeConfig(0));

    ModbusConfigProvider provider(store, validator, makeConfig(9), rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Eeprom), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(4, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(1, store.loadCount);
    TEST_ASSERT_EQUAL_INT(0, store.saveCount);
}

void test_defaults_used_and_saved_when_all_fail(void) {
    FakeStore store(false, true, makeConfig(0));
    FakeValidator validator;
    FakeSource source("SD", ConfigOrigin::Sd, false, makeConfig(0));

    ModbusConfigProvider provider(store, validator, makeConfig(3), rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Default), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(3, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(1, store.saveCount);
    TEST_ASSERT_TRUE(result.message[0] != '\0');
}

void test_invalid_defaults_fail(void) {
    FakeStore store(false, true, makeConfig(0));
    FakeValidator validator(false, 99);

    ModbusConfigProvider provider(store, validator, makeConfig(99), rtuRequirements());

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_FALSE(result.ok);
    TEST_ASSERT_FALSE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::None), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(99, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(0, store.saveCount);
    TEST_ASSERT_TRUE(result.message[0] != '\0');
}

void test_save_failure_keeps_config_ok(void) {
    FakeStore store(false, false, makeConfig(0));
    FakeValidator validator;
    FakeSource source("SD", ConfigOrigin::Sd, true, makeConfig(5));

    ModbusConfigProvider provider(store, validator, makeConfig(9), rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_FALSE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Sd), static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(5, result.config.unitId);
    TEST_ASSERT_TRUE(result.message[0] != '\0');
}

void test_current_reflects_last_load(void) {
    FakeStore store(false, false, makeConfig(0));
    FakeValidator validator;

    ModbusConfigProvider provider(store, validator, makeConfig(3), rtuRequirements());

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_UINT8(result.config.unitId, provider.current().unitId);
    TEST_ASSERT_EQUAL_UINT8(3, provider.current().unitId);
}

void test_max_sources_enforced(void) {
    FakeStore store(false, true, makeConfig(0));
    FakeValidator validator;

    FakeSource s1("s1", ConfigOrigin::Sd, false, makeConfig(0));
    FakeSource s2("s2", ConfigOrigin::Sd, false, makeConfig(0));
    FakeSource s3("s3", ConfigOrigin::Sd, false, makeConfig(0));
    FakeSource s4("s4", ConfigOrigin::Sd, false, makeConfig(0));
    FakeSource s5("s5", ConfigOrigin::Sd, false, makeConfig(0));

    ModbusConfigProvider provider(store, validator, makeConfig(1), rtuRequirements());

    TEST_ASSERT_TRUE(provider.addSource(&s1));
    TEST_ASSERT_TRUE(provider.addSource(&s2));
    TEST_ASSERT_TRUE(provider.addSource(&s3));
    TEST_ASSERT_TRUE(provider.addSource(&s4));
    TEST_ASSERT_FALSE(provider.addSource(&s5));
    TEST_ASSERT_FALSE(provider.addSource(nullptr));
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();

    RUN_TEST(test_source_has_priority_and_is_persisted);
    RUN_TEST(test_first_source_failure_uses_second_source);
    RUN_TEST(test_source_rejected_by_validator_falls_back);
    RUN_TEST(test_eeprom_used_when_sources_fail);
    RUN_TEST(test_defaults_used_and_saved_when_all_fail);
    RUN_TEST(test_invalid_defaults_fail);
    RUN_TEST(test_save_failure_keeps_config_ok);
    RUN_TEST(test_current_reflects_last_load);
    RUN_TEST(test_max_sources_enforced);

    return UNITY_END();
}
