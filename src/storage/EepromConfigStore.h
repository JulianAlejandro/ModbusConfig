#pragma once

#include <cstddef>
#include <cstdint>

#include "core/IConfigStore.h"
#include "storage/IByteStorage.h"

class EepromConfigStore : public IConfigStore {
public:
    static constexpr uint32_t DEFAULT_MAGIC = 0x4D434647;  // "MCFG"
    static constexpr uint16_t DEFAULT_VERSION = 1;
    static constexpr size_t HEADER_SIZE = 10;
    static constexpr size_t PAYLOAD_SIZE = 38;
    static constexpr size_t RECORD_SIZE = HEADER_SIZE + PAYLOAD_SIZE;

    EepromConfigStore(IByteStorage& storage,
                      uint32_t baseAddress = 0,
                      size_t regionSize = 256,
                      uint32_t magic = DEFAULT_MAGIC,
                      uint16_t version = DEFAULT_VERSION);

    bool load(ModbusConfig& out, char* error, size_t errorLen) override;
    bool save(const ModbusConfig& cfg) override;

private:
    IByteStorage& _storage;
    uint32_t _baseAddress;
    size_t _regionSize;
    uint32_t _magic;
    uint16_t _version;

    static void setError(char* error, size_t errorLen, const char* message);
    static void writeU16(uint8_t* dst, uint16_t value);
    static uint16_t readU16(const uint8_t* src);
    static void writeU32(uint8_t* dst, uint32_t value);
    static uint32_t readU32(const uint8_t* src);
    static void serializePayload(const ModbusConfig& cfg, uint8_t* payload);
    static void deserializePayload(const uint8_t* payload, ModbusConfig& cfg);
};
