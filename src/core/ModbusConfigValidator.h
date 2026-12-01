#pragma once

#include "core/IConfigValidator.h"

class ModbusConfigValidator : public IConfigValidator {
public:
    bool validate(const ModbusConfig& cfg,
                  const ConfigRequirements& requirements,
                  char* error,
                  size_t errorLen) override;

private:
    static bool validateRtu(const ModbusConfig& cfg, char* error, size_t errorLen);
    static bool validateTcp(const ModbusConfig& cfg, char* error, size_t errorLen);
    static bool validateUnitId(uint8_t unitId, char* error, size_t errorLen);
};
