#pragma once

#include <cstddef>
#include <cstdint>

#include "core/ModbusConfig.h"

enum class ConfigOrigin : uint8_t {
    None = 0,
    Sd,
    Web,
    Eeprom,
    Default
};

struct ConfigRequirements {
    bool rtu = false;
    bool tcp = false;
};

struct ConfigLoadResult {
    ModbusConfig config{};
    ConfigOrigin origin = ConfigOrigin::None;
    bool ok = false;
    bool persisted = false;
    char message[96] = {0};
};

inline const char* configOriginToString(ConfigOrigin origin) {
    switch (origin) {
        case ConfigOrigin::Sd: return "SD";
        case ConfigOrigin::Web: return "WEB";
        case ConfigOrigin::Eeprom: return "EEPROM";
        case ConfigOrigin::Default: return "DEFAULT";
        case ConfigOrigin::None:
        default: return "NONE";
    }
}
