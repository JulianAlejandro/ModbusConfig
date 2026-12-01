#pragma once

#include <cstdint>

enum class SerialParity : uint8_t {
    None = 0,
    Even,
    Odd
};

struct SerialFormat {
    uint8_t dataBits = 8;
    SerialParity parity = SerialParity::None;
    uint8_t stopBits = 2;
};

struct RtuConfig {
    uint32_t baudrate = 9600;
    int txPin = -1;
    int dePin = -1;
    int rePin = -1;
    SerialFormat serial{};
};

struct TcpConfig {
    uint8_t mac[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
    uint8_t ip[4] = {192, 168, 1, 100};
    uint8_t gateway[4] = {192, 168, 1, 1};
    uint8_t subnet[4] = {255, 255, 255, 0};
    uint8_t dns[4] = {192, 168, 1, 1};
    uint16_t port = 502;
};

struct ModbusConfig {
    uint8_t unitId = 1;
    RtuConfig rtu{};
    TcpConfig tcp{};
};
