#include "storage/EepromConfigStore.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "storage/Crc16.h"

namespace {

constexpr size_t MAGIC_OFFSET = 0;
constexpr size_t VERSION_OFFSET = 4;
constexpr size_t PAYLOAD_SIZE_OFFSET = 6;
constexpr size_t CRC_OFFSET = 8;
constexpr size_t PAYLOAD_OFFSET = 10;

}  // namespace

EepromConfigStore::EepromConfigStore(IByteStorage& storage,
                                     uint32_t baseAddress,
                                     size_t regionSize,
                                     uint32_t magic,
                                     uint16_t version)
    : _storage(storage),
      _baseAddress(baseAddress),
      _regionSize(regionSize),
      _magic(magic),
      _version(version) {}

void EepromConfigStore::setError(char* error, size_t errorLen, const char* message) {
    if (error == nullptr || errorLen == 0) {
        return;
    }

    std::strncpy(error, message, errorLen - 1);
    error[errorLen - 1] = '\0';
}

void EepromConfigStore::writeU16(uint8_t* dst, uint16_t value) {
    dst[0] = static_cast<uint8_t>(value & 0xFF);
    dst[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
}

uint16_t EepromConfigStore::readU16(const uint8_t* src) {
    return static_cast<uint16_t>(src[0]) |
           static_cast<uint16_t>(static_cast<uint16_t>(src[1]) << 8);
}

void EepromConfigStore::writeU32(uint8_t* dst, uint32_t value) {
    dst[0] = static_cast<uint8_t>(value & 0xFF);
    dst[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    dst[2] = static_cast<uint8_t>((value >> 16) & 0xFF);
    dst[3] = static_cast<uint8_t>((value >> 24) & 0xFF);
}

uint32_t EepromConfigStore::readU32(const uint8_t* src) {
    return static_cast<uint32_t>(src[0]) |
           (static_cast<uint32_t>(src[1]) << 8) |
           (static_cast<uint32_t>(src[2]) << 16) |
           (static_cast<uint32_t>(src[3]) << 24);
}

void EepromConfigStore::serializePayload(const ModbusConfig& cfg, uint8_t* payload) {
    payload[0] = cfg.unitId;
    writeU32(payload + 1, cfg.rtu.baudrate);
    writeU16(payload + 5, static_cast<uint16_t>(static_cast<int16_t>(cfg.rtu.txPin)));
    writeU16(payload + 7, static_cast<uint16_t>(static_cast<int16_t>(cfg.rtu.dePin)));
    writeU16(payload + 9, static_cast<uint16_t>(static_cast<int16_t>(cfg.rtu.rePin)));
    payload[11] = cfg.rtu.serial.dataBits;
    payload[12] = static_cast<uint8_t>(cfg.rtu.serial.parity);
    payload[13] = cfg.rtu.serial.stopBits;
    std::memcpy(payload + 14, cfg.tcp.mac, 6);
    std::memcpy(payload + 20, cfg.tcp.ip, 4);
    std::memcpy(payload + 24, cfg.tcp.gateway, 4);
    std::memcpy(payload + 28, cfg.tcp.subnet, 4);
    std::memcpy(payload + 32, cfg.tcp.dns, 4);
    writeU16(payload + 36, cfg.tcp.port);
}

void EepromConfigStore::deserializePayload(const uint8_t* payload, ModbusConfig& cfg) {
    cfg.unitId = payload[0];
    cfg.rtu.baudrate = readU32(payload + 1);
    cfg.rtu.txPin = static_cast<int>(static_cast<int16_t>(readU16(payload + 5)));
    cfg.rtu.dePin = static_cast<int>(static_cast<int16_t>(readU16(payload + 7)));
    cfg.rtu.rePin = static_cast<int>(static_cast<int16_t>(readU16(payload + 9)));
    cfg.rtu.serial.dataBits = payload[11];
    cfg.rtu.serial.parity = static_cast<SerialParity>(payload[12]);
    cfg.rtu.serial.stopBits = payload[13];
    std::memcpy(cfg.tcp.mac, payload + 14, 6);
    std::memcpy(cfg.tcp.ip, payload + 20, 4);
    std::memcpy(cfg.tcp.gateway, payload + 24, 4);
    std::memcpy(cfg.tcp.subnet, payload + 28, 4);
    std::memcpy(cfg.tcp.dns, payload + 32, 4);
    cfg.tcp.port = readU16(payload + 36);
}

bool EepromConfigStore::load(ModbusConfig& out, char* error, size_t errorLen) {
    if (error != nullptr && errorLen > 0) {
        error[0] = '\0';
    }

    if (_regionSize < RECORD_SIZE) {
        setError(error, errorLen, "EEPROM: region demasiado pequena");
        return false;
    }

    uint8_t record[RECORD_SIZE];
    if (!_storage.read(_baseAddress, record, sizeof(record))) {
        setError(error, errorLen, "EEPROM: fallo de lectura");
        return false;
    }

    if (readU32(record + MAGIC_OFFSET) != _magic) {
        setError(error, errorLen, "EEPROM: magic invalido");
        return false;
    }

    if (readU16(record + VERSION_OFFSET) != _version) {
        setError(error, errorLen, "EEPROM: version no soportada");
        return false;
    }

    if (readU16(record + PAYLOAD_SIZE_OFFSET) != PAYLOAD_SIZE) {
        setError(error, errorLen, "EEPROM: tamano de payload invalido");
        return false;
    }

    const uint16_t storedCrc = readU16(record + CRC_OFFSET);
    record[CRC_OFFSET] = 0;
    record[CRC_OFFSET + 1] = 0;
    const uint16_t calculatedCrc =
        crc16Modbus(record + VERSION_OFFSET, RECORD_SIZE - VERSION_OFFSET);
    writeU16(record + CRC_OFFSET, storedCrc);

    if (storedCrc != calculatedCrc) {
        setError(error, errorLen, "EEPROM: CRC invalido");
        return false;
    }

    deserializePayload(record + PAYLOAD_OFFSET, out);
    return true;
}

bool EepromConfigStore::save(const ModbusConfig& cfg) {
    if (_regionSize < RECORD_SIZE) {
        return false;
    }

    uint8_t record[RECORD_SIZE];
    std::memset(record, 0, sizeof(record));

    writeU32(record + MAGIC_OFFSET, _magic);
    writeU16(record + VERSION_OFFSET, _version);
    writeU16(record + PAYLOAD_SIZE_OFFSET, static_cast<uint16_t>(PAYLOAD_SIZE));
    serializePayload(cfg, record + PAYLOAD_OFFSET);

    record[CRC_OFFSET] = 0;
    record[CRC_OFFSET + 1] = 0;
    const uint16_t crc = crc16Modbus(record + VERSION_OFFSET, RECORD_SIZE - VERSION_OFFSET);
    writeU16(record + CRC_OFFSET, crc);

    if (!_storage.write(_baseAddress, record, sizeof(record))) {
        return false;
    }

    uint8_t verify[RECORD_SIZE];
    if (!_storage.read(_baseAddress, verify, sizeof(verify))) {
        return false;
    }

    return std::memcmp(record, verify, sizeof(record)) == 0;
}
