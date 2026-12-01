#include <unity.h>

#include <cstring>
#include <string>

#include "core/DefaultConfigs.h"
#include "storage/EepromConfigStore.h"
#include "storage/IByteStorage.h"
#include "sources/ITextFileReader.h"
#include "sources/ModbusConfigCsvParser.h"
#include "core/ModbusConfigProvider.h"
#include "core/ModbusConfigValidator.h"
#include "sources/SdConfigSource.h"

namespace {

struct FakeTextFileReader : ITextFileReader {
    std::string content;
    bool existsFlag;
    bool readOk;

    FakeTextFileReader()
        : existsFlag(true), readOk(true) {}

    bool exists(const char* path) override {
        (void)path;
        return existsFlag;
    }

    bool readAll(const char* path, char* buffer, size_t bufferSize, size_t& outLength) override {
        (void)path;

        if (!readOk || buffer == nullptr) {
            return false;
        }
        if (content.size() > bufferSize) {
            return false;
        }

        std::memcpy(buffer, content.data(), content.size());
        outLength = content.size();
        return true;
    }
};

struct MemoryByteStorage : IByteStorage {
    static constexpr size_t CAPACITY = 512;

    uint8_t mem[CAPACITY];
    bool readOk;
    bool writeOk;

    MemoryByteStorage() : readOk(true), writeOk(true) {
        std::memset(mem, 0x00, sizeof(mem));
    }

    bool read(uint32_t address, uint8_t* data, size_t length) override {
        if (!readOk || data == nullptr || address + length > CAPACITY) {
            return false;
        }
        std::memcpy(data, mem + address, length);
        return true;
    }

    bool write(uint32_t address, const uint8_t* data, size_t length) override {
        if (!writeOk || data == nullptr || address + length > CAPACITY) {
            return false;
        }
        std::memcpy(mem + address, data, length);
        return true;
    }
};

const char* kValidRtuCsv =
    "Name;Value;Editable;Comment\n"
    "baudrate;19200;SI;Baudrate Modbus RTU\n"
    "txPin;RS485_TX;SI;Pin TX\n"
    "dePin;RS485_DE;SI;Pin DE\n"
    "rePin;RS485_RE;SI;Pin RE\n"
    "RTU Config;SERIAL_8E1;SI;8 data bits, even parity, 1 stop bit\n"
    "Slave ID;7;SI;Modbus slave address\n";

CsvParserContext rtuContext() {
    CsvParserContext ctx;
    ctx.defaults = DefaultConfigs::rtu(17, 33, 33);
    ctx.rs485TxPin = 17;
    ctx.rs485DePin = 33;
    ctx.rs485RePin = 33;
    return ctx;
}

CsvParserContext tcpContext() {
    CsvParserContext ctx;
    ctx.defaults = DefaultConfigs::tcp();
    return ctx;
}

CsvParseResult parse(const std::string& text, const CsvParserContext& ctx) {
    return parseModbusConfigCsv(text.data(), text.size(), ctx);
}

}  // namespace

void setUp(void) {}

void tearDown(void) {}

// ------------------------------------------------------------
// Parser
// ------------------------------------------------------------

void test_parse_rtu_full(void) {
    CsvParseResult result = parse(kValidRtuCsv, rtuContext());

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_INT(6, result.appliedKeys);
    TEST_ASSERT_EQUAL_UINT32(19200, result.config.rtu.baudrate);
    TEST_ASSERT_EQUAL_INT(17, result.config.rtu.txPin);
    TEST_ASSERT_EQUAL_INT(33, result.config.rtu.dePin);
    TEST_ASSERT_EQUAL_INT(33, result.config.rtu.rePin);
    TEST_ASSERT_EQUAL_UINT8(8, result.config.rtu.serial.dataBits);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SerialParity::Even),
                            static_cast<uint8_t>(result.config.rtu.serial.parity));
    TEST_ASSERT_EQUAL_UINT8(1, result.config.rtu.serial.stopBits);
    TEST_ASSERT_EQUAL_UINT8(7, result.config.unitId);
}

void test_parse_tcp_full(void) {
    const std::string csv =
        "Name;Value;Editable;Comment\n"
        "mac address;02:11:22:33:44:55;SI;MAC\n"
        "IP address;10.20.30.40;SI;IP\n"
        "gateway;10.20.30.1;SI;GW\n"
        "subnet;255.255.255.0;SI;Mask\n"
        "dns;10.20.30.2;SI;DNS\n"
        "port;1502;SI;Port\n"
        "Slave ID;9;SI;Unit ID\n";

    CsvParseResult result = parse(csv, tcpContext());

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_INT(7, result.appliedKeys);
    TEST_ASSERT_EQUAL_UINT8(0x02, result.config.tcp.mac[0]);
    TEST_ASSERT_EQUAL_UINT8(0x11, result.config.tcp.mac[1]);
    TEST_ASSERT_EQUAL_UINT8(10, result.config.tcp.ip[0]);
    TEST_ASSERT_EQUAL_UINT8(20, result.config.tcp.ip[1]);
    TEST_ASSERT_EQUAL_UINT8(30, result.config.tcp.ip[2]);
    TEST_ASSERT_EQUAL_UINT8(40, result.config.tcp.ip[3]);
    TEST_ASSERT_EQUAL_UINT8(10, result.config.tcp.gateway[0]);
    TEST_ASSERT_EQUAL_UINT8(0, result.config.tcp.subnet[3]);
    TEST_ASSERT_EQUAL_UINT8(2, result.config.tcp.dns[3]);
    TEST_ASSERT_EQUAL_UINT16(1502, result.config.tcp.port);
    TEST_ASSERT_EQUAL_UINT8(9, result.config.unitId);
}

void test_parse_missing_keys_use_defaults(void) {
    const std::string csv = "baudrate;4800;SI;Only baud\n";
    CsvParseResult result = parse(csv, rtuContext());

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_INT(1, result.appliedKeys);
    TEST_ASSERT_EQUAL_UINT32(4800, result.config.rtu.baudrate);
    TEST_ASSERT_EQUAL_INT(17, result.config.rtu.txPin);
    TEST_ASSERT_EQUAL_INT(33, result.config.rtu.dePin);
    TEST_ASSERT_EQUAL_INT(33, result.config.rtu.rePin);
    TEST_ASSERT_EQUAL_UINT8(1, result.config.unitId);
}

void test_parse_spaces_crlf_comments_and_unknown_keys(void) {
    const std::string csv =
        "# comentario\r\n"
        "\r\n"
        "  baudrate ; 4800 ;SI;spaces\r\n"
        "clave desconocida;valor;SI;ignorar\r\n";

    CsvParseResult result = parse(csv, rtuContext());

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_INT(1, result.appliedKeys);
    TEST_ASSERT_EQUAL_UINT32(4800, result.config.rtu.baudrate);
}

void test_parse_pin_aliases(void) {
    CsvParserContext ctx;
    ctx.defaults = DefaultConfigs::rtu(16, 32, 32);
    ctx.rs485TxPin = 16;
    ctx.rs485DePin = 32;
    ctx.rs485RePin = 32;

    const std::string csv =
        "txPin;RS485_TX;SI;TX\n"
        "dePin;RS485_DE;SI;DE\n"
        "rePin;RS485_RE;SI;RE\n";

    CsvParseResult result = parse(csv, ctx);

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_INT(3, result.appliedKeys);
    TEST_ASSERT_EQUAL_INT(16, result.config.rtu.txPin);
    TEST_ASSERT_EQUAL_INT(32, result.config.rtu.dePin);
    TEST_ASSERT_EQUAL_INT(32, result.config.rtu.rePin);
}

void test_parse_invalid_values_fail(void) {
    CsvParserContext ctx = rtuContext();

    TEST_ASSERT_FALSE(parse("baudrate;abc;SI;x\n", ctx).ok);
    TEST_ASSERT_FALSE(parse("txPin;RS485_XX;SI;x\n", ctx).ok);
    TEST_ASSERT_FALSE(parse("RTU Config;SERIAL_9N1;SI;x\n", ctx).ok);
    TEST_ASSERT_FALSE(parse("mac address;ZZ:11:22:33:44:55;SI;x\n", ctx).ok);
    TEST_ASSERT_FALSE(parse("IP address;192.168.1;SI;x\n", ctx).ok);
    TEST_ASSERT_FALSE(parse("port;70000;SI;x\n", ctx).ok);
    TEST_ASSERT_FALSE(parse("Slave ID;300;SI;x\n", ctx).ok);
}

void test_parse_empty_and_header_only(void) {
    CsvParserContext ctx = rtuContext();

    CsvParseResult empty = parse("", ctx);
    TEST_ASSERT_TRUE(empty.ok);
    TEST_ASSERT_EQUAL_INT(0, empty.appliedKeys);

    CsvParseResult header = parse("Name;Value;Editable;Comment\n", ctx);
    TEST_ASSERT_TRUE(header.ok);
    TEST_ASSERT_EQUAL_INT(0, header.appliedKeys);
}

void test_parse_utf8_bom(void) {
    const std::string csv = "\xEF\xBB\xBF" "baudrate;4800;SI;x\n";
    CsvParseResult result = parse(csv, rtuContext());

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_INT(1, result.appliedKeys);
    TEST_ASSERT_EQUAL_UINT32(4800, result.config.rtu.baudrate);
}

// ------------------------------------------------------------
// SdConfigSource
// ------------------------------------------------------------

void test_source_valid_file(void) {
    FakeTextFileReader reader;
    reader.content = kValidRtuCsv;

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());
    ConfigSourceResult result = source.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_UINT32(19200, result.config.rtu.baudrate);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Sd),
                            static_cast<uint8_t>(source.origin()));
    TEST_ASSERT_EQUAL_STRING("SD", source.name());
}

void test_source_missing_file_fails(void) {
    FakeTextFileReader reader;
    reader.existsFlag = false;

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());
    ConfigSourceResult result = source.load();

    TEST_ASSERT_FALSE(result.ok);
    TEST_ASSERT_EQUAL_STRING("SD: CSV no encontrado", result.message);
}

void test_source_read_failure_fails(void) {
    FakeTextFileReader reader;
    reader.content = kValidRtuCsv;
    reader.readOk = false;

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());
    ConfigSourceResult result = source.load();

    TEST_ASSERT_FALSE(result.ok);
    TEST_ASSERT_EQUAL_STRING("SD: fallo de lectura", result.message);
}

void test_source_too_large_fails(void) {
    FakeTextFileReader reader;
    reader.content = std::string(SdConfigSource::MAX_CSV_BYTES + 1, 'a');

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());
    ConfigSourceResult result = source.load();

    TEST_ASSERT_FALSE(result.ok);
}

void test_source_without_recognized_keys_fails(void) {
    FakeTextFileReader reader;
    reader.content = "Name;Value;Editable;Comment\nfoo;bar;SI;x\n";

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());
    ConfigSourceResult result = source.load();

    TEST_ASSERT_FALSE(result.ok);
    TEST_ASSERT_EQUAL_STRING("SD: CSV sin claves reconocidas", result.message);
}

// ------------------------------------------------------------
// Integration: SD -> EEPROM -> defaults
// ------------------------------------------------------------

void test_integration_sd_wins_and_persists(void) {
    FakeTextFileReader reader;
    reader.content = kValidRtuCsv;

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());

    MemoryByteStorage memory;
    EepromConfigStore store(memory, 0x0000, 256);
    ModbusConfigValidator validator;
    CsvParserContext ctx = rtuContext();

    ConfigRequirements requirements;
    requirements.rtu = true;

    ModbusConfigProvider provider(store, validator, ctx.defaults, requirements);
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Sd),
                            static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT32(19200, result.config.rtu.baudrate);
    TEST_ASSERT_EQUAL_UINT8(7, result.config.unitId);

    ModbusConfig stored;
    char error[96];
    TEST_ASSERT_TRUE(store.load(stored, error, sizeof(error)));
    TEST_ASSERT_EQUAL_UINT32(19200, stored.rtu.baudrate);
    TEST_ASSERT_EQUAL_UINT8(7, stored.unitId);
}

void test_integration_invalid_sd_falls_back_to_eeprom(void) {
    FakeTextFileReader reader;
    reader.content = "baudrate;12345;SI;invalid baud\n";

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());

    ModbusConfig storedConfig = DefaultConfigs::rtu(17, 33, 33);
    storedConfig.unitId = 4;

    MemoryByteStorage memory;
    EepromConfigStore store(memory, 0x0000, 256);
    TEST_ASSERT_TRUE(store.save(storedConfig));

    ModbusConfigValidator validator;
    CsvParserContext ctx = rtuContext();

    ConfigRequirements requirements;
    requirements.rtu = true;

    ModbusConfigProvider provider(store, validator, ctx.defaults, requirements);
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Eeprom),
                            static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT8(4, result.config.unitId);
}

void test_integration_all_fail_uses_defaults(void) {
    FakeTextFileReader reader;
    reader.existsFlag = false;

    SdConfigSource source(reader, "/sysconf.csv", rtuContext());

    MemoryByteStorage memory;
    EepromConfigStore store(memory, 0x0000, 256);
    ModbusConfigValidator validator;
    CsvParserContext ctx = rtuContext();

    ConfigRequirements requirements;
    requirements.rtu = true;

    ModbusConfigProvider provider(store, validator, ctx.defaults, requirements);
    TEST_ASSERT_TRUE(provider.addSource(&source));

    ConfigLoadResult result = provider.load();

    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_TRUE(result.persisted);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ConfigOrigin::Default),
                            static_cast<uint8_t>(result.origin));
    TEST_ASSERT_EQUAL_UINT32(9600, result.config.rtu.baudrate);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();

    RUN_TEST(test_parse_rtu_full);
    RUN_TEST(test_parse_tcp_full);
    RUN_TEST(test_parse_missing_keys_use_defaults);
    RUN_TEST(test_parse_spaces_crlf_comments_and_unknown_keys);
    RUN_TEST(test_parse_pin_aliases);
    RUN_TEST(test_parse_invalid_values_fail);
    RUN_TEST(test_parse_empty_and_header_only);
    RUN_TEST(test_parse_utf8_bom);

    RUN_TEST(test_source_valid_file);
    RUN_TEST(test_source_missing_file_fails);
    RUN_TEST(test_source_read_failure_fails);
    RUN_TEST(test_source_too_large_fails);
    RUN_TEST(test_source_without_recognized_keys_fails);

    RUN_TEST(test_integration_sd_wins_and_persists);
    RUN_TEST(test_integration_invalid_sd_falls_back_to_eeprom);
    RUN_TEST(test_integration_all_fail_uses_defaults);

    return UNITY_END();
}
