#pragma once

#include <cstddef>

#include "core/ConfigTypes.h"
#include "core/IConfigSource.h"
#include "core/IConfigStore.h"
#include "core/IConfigValidator.h"
#include "core/ModbusConfig.h"

class ModbusConfigProvider {
public:
    static constexpr size_t MAX_SOURCES = 4;

    ModbusConfigProvider(IConfigStore& store,
                         IConfigValidator& validator,
                         const ModbusConfig& defaults,
                         const ConfigRequirements& requirements);

    bool addSource(IConfigSource* source);
    ConfigLoadResult load();

    const ModbusConfig& current() const { return _current; }

private:
    IConfigSource* _sources[MAX_SOURCES];
    size_t _sourceCount;
    IConfigStore& _store;
    IConfigValidator& _validator;
    ModbusConfig _defaults;
    ModbusConfig _current;
    ConfigRequirements _requirements;
};
