#pragma once

#include <cstddef>

#include "core/ModbusConfig.h"

class IConfigStore {
public:
    virtual ~IConfigStore() = default;

    virtual bool load(ModbusConfig& out, char* error, size_t errorLen) = 0;
    virtual bool save(const ModbusConfig& cfg) = 0;
};
