#include "core/ModbusConfigProvider.h"

#include <cstring>

namespace {

void appendMessage(char* dst, size_t dstLen, const char* message) {
    if (dst == nullptr || dstLen == 0 || message == nullptr || message[0] == '\0') {
        return;
    }

    size_t used = std::strlen(dst);
    if (used >= dstLen - 1) {
        return;
    }

    if (used > 0) {
        dst[used++] = ' ';
        if (used >= dstLen - 1) {
            dst[dstLen - 1] = '\0';
            return;
        }
    }

    std::strncat(dst, message, dstLen - used - 1);
}

}  // namespace

ModbusConfigProvider::ModbusConfigProvider(IConfigStore& store,
                                           IConfigValidator& validator,
                                           const ModbusConfig& defaults,
                                           const ConfigRequirements& requirements)
    : _sourceCount(0),
      _store(store),
      _validator(validator),
      _defaults(defaults),
      _current(defaults),
      _requirements(requirements) {
    for (size_t i = 0; i < MAX_SOURCES; ++i) {
        _sources[i] = nullptr;
    }
}

bool ModbusConfigProvider::addSource(IConfigSource* source) {
    if (source == nullptr || _sourceCount >= MAX_SOURCES) {
        return false;
    }

    _sources[_sourceCount++] = source;
    return true;
}

ConfigLoadResult ModbusConfigProvider::load() {
    ConfigLoadResult result;
    char error[96] = {0};

    for (size_t i = 0; i < _sourceCount; ++i) {
        ConfigSourceResult sourceResult = _sources[i]->load();

        if (!sourceResult.ok) {
            appendMessage(result.message, sizeof(result.message), sourceResult.message);
            continue;
        }

        error[0] = '\0';
        if (!_validator.validate(sourceResult.config, _requirements, error, sizeof(error))) {
            appendMessage(result.message, sizeof(result.message), error);
            continue;
        }

        bool saved = _store.save(sourceResult.config);

        _current = sourceResult.config;
        result.config = sourceResult.config;
        result.origin = _sources[i]->origin();
        result.ok = true;
        result.persisted = saved;

        if (!saved) {
            appendMessage(result.message, sizeof(result.message), "config no persistida");
        }

        return result;
    }

    ModbusConfig stored;
    error[0] = '\0';

    if (_store.load(stored, error, sizeof(error))) {
        error[0] = '\0';
        if (_validator.validate(stored, _requirements, error, sizeof(error))) {
            _current = stored;
            result.config = stored;
            result.origin = ConfigOrigin::Eeprom;
            result.ok = true;
            result.persisted = true;
            return result;
        }

        appendMessage(result.message, sizeof(result.message), error);
    } else {
        appendMessage(result.message, sizeof(result.message), error);
    }

    error[0] = '\0';
    if (!_validator.validate(_defaults, _requirements, error, sizeof(error))) {
        appendMessage(result.message, sizeof(result.message), error);
        result.config = _defaults;
        result.origin = ConfigOrigin::None;
        result.ok = false;
        result.persisted = false;
        return result;
    }

    bool saved = _store.save(_defaults);

    _current = _defaults;
    result.config = _defaults;
    result.origin = ConfigOrigin::Default;
    result.ok = true;
    result.persisted = saved;

    if (!saved) {
        appendMessage(result.message, sizeof(result.message), "defaults no persistidos");
    }

    return result;
}
