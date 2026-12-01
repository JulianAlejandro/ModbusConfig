#include <unity.h>

#include <cstring>

#include "storage/Crc16.h"
#include "core/DefaultConfigs.h"
#include "storage/EepromConfigStore.h"
#include "storage/IByteStorage.h"

namespace {

struct MemoryByteStorage : IByteStorage {
    static constexpr size_t CAPACITY = 512;

    uint8_t mem[CAPACITY];
    bool readOk;
    bool writeOk;
    int readCount;
    int writeCount;

    MemoryByteStorage() : readOk(true), writeOk(true), readCount(0), writeCount(0) {
        std::memset(mem, 0x00, sizeof(mem));
    }

    bool read(uint32_t address, uint8_t* data, size_t length) override {
        readCount++;

        if (!readOk) {
            return false;
        }
        if (data == nullptr || address + length > CAPACITY) {
            return false;
        }

        std::memcpy(data, mem + address, length);
        return true;
    }

    bool write(uint32_t address, const uint8_t* data, size_t length) override {
        writeCount++;

        if (!writeOk) {
            return false;
        }
        if (data == nullptr || address + length > CAPACITY) {
            return false;
        }

        std::memcpy(mem + address, data, length);
        return true;
    }
};

struct DiscardingStorage : IByteStorage {
    bool read(uint32_t address, uint8_t* data, size_t length) override {
        (void)address;

        if (data == nullptr) {
            return false;
        }

        std::memset(data, 0x00, length);
        return true;
    }

    bool write(uint32_t address, const uint8_t* data, size_t length) override {
        (void)address;
        (void)data;
        (void)length;
        return true;
    }
};

}  // namespace

void setUp(void) {}

void tearDown(void) {}

void test_crc16_known_vector(void) {
    const uint8_t data[] = "123456789";
    TEST_ASSERT_EQUAL_HEX16(0x4B37, crc16Modbus(data, 9));
}

void test_save_load_roundtrip_rtu(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);

    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);
    cfg.unitId = 7;
    cfg.rtu.baudrate = 19200;
    cfg.rtu.serial.parity = SerialParity::Even;
    cfg.rtu.serial.stopBits = 1;

    TEST_ASSERT_TRUE(store.save(cfg));

    ModbusConfig loaded;
    char error[96];
    TEST_ASSERT_TRUE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_UINT8(7, loaded.unitId);
    TEST_ASSERT_EQUAL_UINT32(19200, loaded.rtu.baudrate);
    TEST_ASSERT_EQUAL_INT(17, loaded.rtu.txPin);
    TEST_ASSERT_EQUAL_INT(33, loaded.rtu.dePin);
    TEST_ASSERT_EQUAL_INT(33, loaded.rtu.rePin);
    TEST_ASSERT_EQUAL_UINT8(8, loaded.rtu.serial.dataBits);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SerialParity::Even),
                            static_cast<uint8_t>(loaded.rtu.serial.parity));
    TEST_ASSERT_EQUAL_UINT8(1, loaded.rtu.serial.stopBits);
}

void test_save_load_roundtrip_tcp(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);

    ModbusConfig cfg = DefaultConfigs::tcp();
    cfg.unitId = 9;
    cfg.tcp.port = 1502;
    cfg.tcp.ip[0] = 10;
    cfg.tcp.ip[1] = 20;
    cfg.tcp.ip[2] = 30;
    cfg.tcp.ip[3] = 40;
    cfg.tcp.mac[0] = 0x02;

    TEST_ASSERT_TRUE(store.save(cfg));

    ModbusConfig loaded;
    char error[96];
    TEST_ASSERT_TRUE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_UINT8(9, loaded.unitId);
    TEST_ASSERT_EQUAL_UINT16(1502, loaded.tcp.port);
    TEST_ASSERT_EQUAL_UINT8(10, loaded.tcp.ip[0]);
    TEST_ASSERT_EQUAL_UINT8(20, loaded.tcp.ip[1]);
    TEST_ASSERT_EQUAL_UINT8(30, loaded.tcp.ip[2]);
    TEST_ASSERT_EQUAL_UINT8(40, loaded.tcp.ip[3]);
    TEST_ASSERT_EQUAL_UINT8(0x02, loaded.tcp.mac[0]);
}

void test_save_load_roundtrip_dual(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);

    ModbusConfig cfg = DefaultConfigs::dual(16, 32, 32);
    cfg.unitId = 12;
    cfg.rtu.baudrate = 115200;
    cfg.tcp.port = 5020;

    TEST_ASSERT_TRUE(store.save(cfg));

    ModbusConfig loaded;
    char error[96];
    TEST_ASSERT_TRUE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_UINT8(12, loaded.unitId);
    TEST_ASSERT_EQUAL_UINT32(115200, loaded.rtu.baudrate);
    TEST_ASSERT_EQUAL_INT(16, loaded.rtu.txPin);
    TEST_ASSERT_EQUAL_INT(32, loaded.rtu.dePin);
    TEST_ASSERT_EQUAL_INT(32, loaded.rtu.rePin);
    TEST_ASSERT_EQUAL_UINT16(5020, loaded.tcp.port);
}

void test_base_address_and_guard_bytes(void) {
    MemoryByteStorage storage;
    std::memset(storage.mem, 0xAA, sizeof(storage.mem));

    EepromConfigStore store(storage, 0x0040, 256);
    ModbusConfig cfg = DefaultConfigs::rtu(17, 33, 33);

    TEST_ASSERT_TRUE(store.save(cfg));

    TEST_ASSERT_EQUAL_UINT8(0xAA, storage.mem[0x003F]);
    TEST_ASSERT_EQUAL_UINT8(0xAA, storage.mem[0x0000]);

    ModbusConfig loaded;
    char error[96];
    TEST_ASSERT_TRUE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_UINT32(9600, loaded.rtu.baudrate);
}

void test_invalid_magic_fails(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);
    char error[96];

    TEST_ASSERT_TRUE(store.save(DefaultConfigs::rtu(17, 33, 33)));
    storage.mem[0] ^= 0x01;

    ModbusConfig loaded;
    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: magic invalido", error);
}

void test_invalid_version_fails(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);
    char error[96];

    TEST_ASSERT_TRUE(store.save(DefaultConfigs::rtu(17, 33, 33)));
    storage.mem[4] = 0x02;

    ModbusConfig loaded;
    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: version no soportada", error);
}

void test_invalid_payload_size_fails(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);
    char error[96];

    TEST_ASSERT_TRUE(store.save(DefaultConfigs::rtu(17, 33, 33)));
    storage.mem[6] = 0x00;
    storage.mem[7] = 0x00;

    ModbusConfig loaded;
    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: tamano de payload invalido", error);
}

void test_invalid_crc_fails(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);
    char error[96];

    TEST_ASSERT_TRUE(store.save(DefaultConfigs::rtu(17, 33, 33)));
    storage.mem[8] ^= 0xFF;

    ModbusConfig loaded;
    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: CRC invalido", error);
}

void test_corrupted_payload_fails_crc(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);
    char error[96];

    TEST_ASSERT_TRUE(store.save(DefaultConfigs::rtu(17, 33, 33)));
    storage.mem[12] ^= 0xFF;  // payload

    ModbusConfig loaded;
    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: CRC invalido", error);
}

void test_empty_storage_fails(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);
    ModbusConfig loaded;
    char error[96];

    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
}

void test_read_failure_fails(void) {
    MemoryByteStorage storage;
    storage.readOk = false;

    EepromConfigStore store(storage, 0x0000, 256);
    ModbusConfig loaded;
    char error[96];

    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: fallo de lectura", error);
}

void test_write_failure_fails(void) {
    MemoryByteStorage storage;
    storage.writeOk = false;

    EepromConfigStore store(storage, 0x0000, 256);

    TEST_ASSERT_FALSE(store.save(DefaultConfigs::rtu(17, 33, 33)));
}

void test_save_verification_fails_when_data_not_persisted(void) {
    DiscardingStorage storage;
    EepromConfigStore store(storage, 0x0000, 256);

    TEST_ASSERT_FALSE(store.save(DefaultConfigs::rtu(17, 33, 33)));
}

void test_save_verification_fails_when_read_fails(void) {
    MemoryByteStorage storage;
    storage.readOk = false;

    EepromConfigStore store(storage, 0x0000, 256);

    TEST_ASSERT_FALSE(store.save(DefaultConfigs::rtu(17, 33, 33)));
}

void test_region_too_small_fails(void) {
    MemoryByteStorage storage;
    EepromConfigStore store(storage, 0x0000, 10);
    ModbusConfig loaded;
    char error[96];

    TEST_ASSERT_FALSE(store.save(DefaultConfigs::rtu(17, 33, 33)));
    TEST_ASSERT_FALSE(store.load(loaded, error, sizeof(error)));
    TEST_ASSERT_EQUAL_STRING("EEPROM: region demasiado pequena", error);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();

    RUN_TEST(test_crc16_known_vector);
    RUN_TEST(test_save_load_roundtrip_rtu);
    RUN_TEST(test_save_load_roundtrip_tcp);
    RUN_TEST(test_save_load_roundtrip_dual);
    RUN_TEST(test_base_address_and_guard_bytes);
    RUN_TEST(test_invalid_magic_fails);
    RUN_TEST(test_invalid_version_fails);
    RUN_TEST(test_invalid_payload_size_fails);
    RUN_TEST(test_invalid_crc_fails);
    RUN_TEST(test_corrupted_payload_fails_crc);
    RUN_TEST(test_empty_storage_fails);
    RUN_TEST(test_read_failure_fails);
    RUN_TEST(test_write_failure_fails);
    RUN_TEST(test_save_verification_fails_when_data_not_persisted);
    RUN_TEST(test_save_verification_fails_when_read_fails);
    RUN_TEST(test_region_too_small_fails);

    return UNITY_END();
}
