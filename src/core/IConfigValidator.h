#pragma once

#include <cstddef>

#include "core/ConfigTypes.h"

class IConfigValidator {
public:
    virtual ~IConfigValidator() = default;

    virtual bool validate(const ModbusConfig& cfg,
                          const ConfigRequirements& requirements,
                          char* error,
                          size_t errorLen) = 0;
};
