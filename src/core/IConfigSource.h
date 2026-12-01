#pragma once

#include "core/ConfigTypes.h"

struct ConfigSourceResult {
    bool ok = false;
    ModbusConfig config{};
    char message[64] = {0};
};

class IConfigSource {
public:
    virtual ~IConfigSource() = default;

    virtual const char* name() const = 0;
    virtual ConfigOrigin origin() const = 0;
    virtual ConfigSourceResult load() = 0;
};
