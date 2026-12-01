#include "core/ModbusConfigValidator.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {

void setError(char* error, size_t errorLen, const char* format, ...) {
    if (error == nullptr || errorLen == 0) {
        return;
    }

    va_list args;
    va_start(args, format);
    std::vsnprintf(error, errorLen, format, args);
    va_end(args);
}

bool isStandardBaudrate(uint32_t baudrate) {
    switch (baudrate) {
        case 1200:
        case 2400:
        case 4800:
        case 9600:
        case 19200:
        case 38400:
        case 57600:
        case 115200:
            return true;
        default:
            return false;
    }
}

bool isValidOutputPin(int pin) {
    if (pin < 0 || pin > 33) {
        return false;
    }
    if (pin >= 6 && pin <= 11) {
        return false;  // flash SPI
    }
    if (pin == 20 || pin == 24) {
        return false;
    }
    if (pin >= 28 && pin <= 31) {
        return false;
    }
    return true;
}

bool isAllBytes(const uint8_t* data, size_t length, uint8_t value) {
    for (size_t i = 0; i < length; ++i) {
        if (data[i] != value) {
            return false;
        }
    }
    return true;
}

bool isZeroIp(const uint8_t ip[4]) {
    return isAllBytes(ip, 4, 0x00);
}

bool isValidParity(SerialParity parity) {
    return parity == SerialParity::None ||
           parity == SerialParity::Even ||
           parity == SerialParity::Odd;
}

}  // namespace

bool ModbusConfigValidator::validateUnitId(uint8_t unitId, char* error, size_t errorLen) {
    if (unitId < 1 || unitId > 247) {
        setError(error, errorLen, "unitId invalido: %u (debe ser 1..247)", (unsigned)unitId);
        return false;
    }
    return true;
}

bool ModbusConfigValidator::validateRtu(const ModbusConfig& cfg, char* error, size_t errorLen) {
    if (!isStandardBaudrate(cfg.rtu.baudrate)) {
        setError(error, errorLen, "RTU baudrate invalido: %lu",
                 (unsigned long)cfg.rtu.baudrate);
        return false;
    }

    if (!isValidOutputPin(cfg.rtu.txPin)) {
        setError(error, errorLen, "RTU txPin invalido: %d", cfg.rtu.txPin);
        return false;
    }

    if (!isValidOutputPin(cfg.rtu.dePin)) {
        setError(error, errorLen, "RTU dePin invalido: %d", cfg.rtu.dePin);
        return false;
    }

    if (cfg.rtu.rePin != -1 && !isValidOutputPin(cfg.rtu.rePin)) {
        setError(error, errorLen, "RTU rePin invalido: %d", cfg.rtu.rePin);
        return false;
    }

    if (cfg.rtu.txPin == cfg.rtu.dePin || cfg.rtu.txPin == cfg.rtu.rePin) {
        setError(error, errorLen, "RTU txPin no puede coincidir con dePin/rePin");
        return false;
    }

    if (cfg.rtu.serial.dataBits < 5 || cfg.rtu.serial.dataBits > 8) {
        setError(error, errorLen, "RTU dataBits invalido: %u",
                 (unsigned)cfg.rtu.serial.dataBits);
        return false;
    }

    if (!isValidParity(cfg.rtu.serial.parity)) {
        setError(error, errorLen, "RTU parity invalida");
        return false;
    }

    if (cfg.rtu.serial.stopBits < 1 || cfg.rtu.serial.stopBits > 2) {
        setError(error, errorLen, "RTU stopBits invalido: %u",
                 (unsigned)cfg.rtu.serial.stopBits);
        return false;
    }

    return true;
}

bool ModbusConfigValidator::validateTcp(const ModbusConfig& cfg, char* error, size_t errorLen) {
    if (cfg.tcp.port == 0) {
        setError(error, errorLen, "TCP port invalido: 0");
        return false;
    }

    if (isAllBytes(cfg.tcp.mac, 6, 0x00) || isAllBytes(cfg.tcp.mac, 6, 0xFF)) {
        setError(error, errorLen, "TCP MAC invalida");
        return false;
    }

    if (isZeroIp(cfg.tcp.ip)) {
        setError(error, errorLen, "TCP IP invalida: 0.0.0.0");
        return false;
    }

    return true;
}

bool ModbusConfigValidator::validate(const ModbusConfig& cfg,
                                     const ConfigRequirements& requirements,
                                     char* error,
                                     size_t errorLen) {
    if (error != nullptr && errorLen > 0) {
        error[0] = '\0';
    }

    if (!requirements.rtu && !requirements.tcp) {
        return true;
    }

    if (!validateUnitId(cfg.unitId, error, errorLen)) {
        return false;
    }

    if (requirements.rtu && !validateRtu(cfg, error, errorLen)) {
        return false;
    }

    if (requirements.tcp && !validateTcp(cfg, error, errorLen)) {
        return false;
    }

    return true;
}
