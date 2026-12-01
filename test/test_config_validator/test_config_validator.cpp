#include <unity.h>

#include <cstring>

#include "core/DefaultConfigs.h"
#include "core/ModbusConfigProvider.h"
#include "core/ModbusConfigValidator.h"

namespace {

ConfigRequirements rtuRequirements() {
    ConfigRequirements req;
    req.rtu = true;
    req.tcp = false;
    return req;
}

ConfigRequirements tcpRequirements() {
    ConfigRequirements req;
    req.rtu = false;
    req.tcp = true;
    return req;
}

ConfigRequirements dualRequirements() {
    ConfigRequirements req;
    req.rtu = true;
    req.tcp = true;
    return req;
}

struct FakeSource : IConfigSource {
    bool ok;
    ModbusConfig config;
    int loadCount;

    explicit FakeSource(bool loadOk, const ModbusConfig& cfg)
        : ok(loadOk), config(cfg), loadCount(0) {}

    const char* name() const override { return "fake"; }
    ConfigOrigin origin() const override { return ConfigOrigin::Sd; }

    ConfigSourceResult load() override {
        loadCount++;

        ConfigSourceResult result;
        result.ok = ok;
        result.config = config;

        if (!ok) {
            std::strncpy(result.message, "fake source failed", sizeof(result.message) - 1);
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
                std::strncpy(error, "fake store load failed", errorLen - 1);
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

}  // namespace

void setUp(void) {}

void tearDown(void) {}

// ------------------------------------------------------------
// RTU
// ------------------------------------------------------------

void test_rtu_valid_defaults(void) {
    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    ModbusConfigValidator validator;
    char error[96];

    TEST_ASSERT_TRUE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_rtu_rejects_non_standard_baudrate(void) {
    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    ModbusConfigValidator validator;
    char error[96];

    cfg.rtu.baudrate = 12345;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_rtu_rejects_invalid_pins(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.txPin = 6;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.txPin = 20;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.txPin = 34;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(-2, 33, 33);
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.txPin = 33;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_rtu_allows_minus_one_re_pin_and_shared_de_re(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, -1);
    TEST_ASSERT_TRUE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(17, 33, 33);
    TEST_ASSERT_TRUE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_rtu_rejects_invalid_serial_format(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.serial.dataBits = 9;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.serial.stopBits = 3;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.rtu.serial.parity = static_cast<SerialParity>(99);
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_rtu_rejects_invalid_unit_id(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.unitId = 0;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg.unitId = 248;
    TEST_ASSERT_FALSE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg.unitId = 1;
    TEST_ASSERT_TRUE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));

    cfg.unitId = 247;
    TEST_ASSERT_TRUE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_requirements_ignore_unused_transport(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig rtuCfg = DefaultConfigs::rtu(17, 33, 33);
    rtuCfg.tcp.port = 0;
    std::memset(rtuCfg.tcp.mac, 0x00, sizeof(rtuCfg.tcp.mac));
    std::memset(rtuCfg.tcp.ip, 0x00, sizeof(rtuCfg.tcp.ip));
    TEST_ASSERT_TRUE(validator.validate(rtuCfg, rtuRequirements(), error, sizeof(error)));

    ModbusConfig tcpCfg = DefaultConfigs::tcp();
    tcpCfg.rtu.baudrate = 1;
    tcpCfg.rtu.txPin = -1;
    tcpCfg.rtu.dePin = -1;
    tcpCfg.rtu.rePin = -1;
    TEST_ASSERT_TRUE(validator.validate(tcpCfg, tcpRequirements(), error, sizeof(error)));
}

void test_dual_requires_both_sections(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::dual(17, 33, 33);
    TEST_ASSERT_TRUE(validator.validate(cfg, dualRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::dual(17, 33, 33);
    cfg.tcp.port = 0;
    TEST_ASSERT_FALSE(validator.validate(cfg, dualRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::dual(17, 33, 33);
    cfg.rtu.baudrate = 1;
    TEST_ASSERT_FALSE(validator.validate(cfg, dualRequirements(), error, sizeof(error)));
}

// ------------------------------------------------------------
// TCP
// ------------------------------------------------------------

void test_tcp_valid_defaults(void) {
    ModbusConfig cfg = DefaultConfigs::tcp();
    ModbusConfigValidator validator;
    char error[96];

    TEST_ASSERT_TRUE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));
    TEST_ASSERT_EQUAL_UINT16(502, cfg.tcp.port);
    TEST_ASSERT_EQUAL_UINT8(192, cfg.tcp.ip[0]);
    TEST_ASSERT_EQUAL_UINT8(168, cfg.tcp.ip[1]);
    TEST_ASSERT_EQUAL_UINT8(58, cfg.tcp.ip[2]);
    TEST_ASSERT_EQUAL_UINT8(10, cfg.tcp.ip[3]);
    TEST_ASSERT_EQUAL_UINT8(1, cfg.unitId);
}

void test_tcp_rejects_port_zero(void) {
    ModbusConfig cfg = DefaultConfigs::tcp();
    ModbusConfigValidator validator;
    char error[96];

    cfg.tcp.port = 0;
    TEST_ASSERT_FALSE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));
}

void test_tcp_accepts_boundary_ports(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::tcp();
    cfg.tcp.port = 1;
    TEST_ASSERT_TRUE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));

    cfg.tcp.port = 65535;
    TEST_ASSERT_TRUE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));
}

void test_tcp_rejects_invalid_mac(void) {
    ModbusConfigValidator validator;
    char error[96];

    ModbusConfig cfg = DefaultConfigs::tcp();
    std::memset(cfg.tcp.mac, 0x00, sizeof(cfg.tcp.mac));
    TEST_ASSERT_FALSE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));

    cfg = DefaultConfigs::tcp();
    std::memset(cfg.tcp.mac, 0xFF, sizeof(cfg.tcp.mac));
    TEST_ASSERT_FALSE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));
}

void test_tcp_rejects_zero_ip(void) {
    ModbusConfig cfg = DefaultConfigs::tcp();
    ModbusConfigValidator validator;
    char error[96];

    std::memset(cfg.tcp.ip, 0x00, sizeof(cfg.tcp.ip));
    TEST_ASSERT_FALSE(validator.validate(cfg, tcpRequirements(), error, sizeof(error)));
}

// ------------------------------------------------------------
// Defaults
// ------------------------------------------------------------

void test_default_rtu_values_and_validation(void) {
    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    ModbusConfigValidator validator;
    char error[96];

    TEST_ASSERT_EQUAL_UINT32(9600, cfg.rtu.baudrate);
    TEST_ASSERT_EQUAL_INT(17, cfg.rtu.txPin);
    TEST_ASSERT_EQUAL_INT(33, cfg.rtu.dePin);
    TEST_ASSERT_EQUAL_INT(33, cfg.rtu.rePin);
    TEST_ASSERT_EQUAL_UINT8(8, cfg.rtu.serial.dataBits);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SerialParity::None),
                            static_cast<uint8_t>(cfg.rtu.serial.parity));
    TEST_ASSERT_EQUAL_UINT8(2, cfg.rtu.serial.stopBits);
    TEST_ASSERT_EQUAL_UINT8(1, cfg.unitId);
    TEST_ASSERT_TRUE(validator.validate(cfg, rtuRequirements(), error, sizeof(error)));
}

void test_default_dual_passes_both_requirements(void) {
    ModbusConfig cfg = DefaultConfigs::dual(17, 33, 33);
    ModbusConfigValidator validator;
    char error[96];

    TEST_ASSERT_TRUE(validator.validate(cfg, dualRequirements(), error, sizeof(error)));
}

// ------------------------------------------------------------
// Integration with provider
// ------------------------------------------------------------

void test_provider_falls_back_to_defaults_on_invalid_source(void) {
    ModbusConfig invalid = DefaultConfigs::rtu(17, 33, 33);
    invalid.rtu.baudrate = 12345;

    FakeSource source(true, invalid);
    FakeStore store(false, true, ModbusConfig());
    ModbusConfigValidator validator;

    ModbusConfigProvider provider(store, validator, DefaultConfigs::rtu(17, 33, 33),
                                  rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Default),
                            static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT32(9600, result.config.rtu.baudrate);
    TEST_ASSERT_EQUAL_INT(1, source.loadCount);
    TEST_ASSERT_EQUAL_INT(1, store.saveCount);
}

void test_provider_uses_valid_source(void) {
    ModbusConfig valid = DefaultConfigs::rtu(17, 33, 33);
    valid.unitId = 5;

    FakeSource source(true, valid);
    FakeStore store(false, true, ModbusConfig());
    ModbusConfigValidator validator;

    ModbusConfigProvider provider(store, validator, DefaultConfigs::rtu(17, 33, 33),
                                  rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Sd),
                            static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(5, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(0, store.loadCount);
    TEST_ASSERT_EQUAL_INT(1, store.saveCount);
}

void test_provider_falls_back_to_eeprom_after_invalid_source(void) {
    ModbusConfig invalid = DefaultConfigs::rtu(17, 33, 33);
    invalid.unitId = 0;

    ModbusConfig stored = DefaultConfigs::rtu(17, 33, 33);
    stored.unitId = 4;

    FakeSource source(true, invalid);
    FakeStore store(true, true, stored);
    ModbusConfigValidator validator;

    ModbusConfigProvider provider(store, validator, DefaultConfigs::rtu(17, 33, 33),
                                  rtuRequirements());
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Eeprom),
                            static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(4, result.config.unitId);
    TEST_ASSERT_EQUAL_INT(1, store.loadCount);
    TEST_ASSERT_EQUAL_INT(0, store.saveCount);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();

    RUN_TEST(test_rtu_valid_defaults);
    RUN_TEST(test_rtu_rejects_non_standard_baudrate);
    RUN_TEST(test_rtu_rejects_invalid_pins);
    RUN_TEST(test_rtu_allows_minus_one_re_pin_and_shared_de_re);
    RUN_TEST(test_rtu_rejects_invalid_serial_format);
    RUN_TEST(test_rtu_rejects_invalid_unit_id);
    RUN_TEST(test_requirements_ignore_unused_transport);
    RUN_TEST(test_dual_requires_both_sections);

    RUN_TEST(test_tcp_valid_defaults);
    RUN_TEST(test_tcp_rejects_port_zero);
    RUN_TEST(test_tcp_accepts_boundary_ports);
    RUN_TEST(test_tcp_rejects_invalid_mac);
    RUN_TEST(test_tcp_rejects_zero_ip);

    RUN_TEST(test_default_rtu_values_and_validation);
    RUN_TEST(test_default_dual_passes_both_requirements);

    RUN_TEST(test_provider_falls_back_to_defaults_on_invalid_source);
    RUN_TEST(test_provider_uses_valid_source);
    RUN_TEST(test_provider_falls_back_to_eeprom_after_invalid_source);

    return UNITY_END();
}
