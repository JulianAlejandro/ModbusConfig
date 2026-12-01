#pragma once

#include <cstddef>
#include <cstdint>

class IByteStorage {
public:
    virtual ~IByteStorage() = default;

    virtual bool read(uint32_t address, uint8_t* data, size_t length) = 0;
    virtual bool write(uint32_t address, const uint8_t* data, size_t length) = 0;
};
