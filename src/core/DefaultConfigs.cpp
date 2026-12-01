#include "core/DefaultConfigs.h"

#include <cstring>

namespace {

void applyRtuDefaults(ModbusConfig& cfg, int txPin, int dePin, int rePin) {
    cfg.unitId = 1;
    cfg.rtu.baudrate = 9600;
    cfg.rtu.txPin = txPin;
    cfg.rtu.dePin = dePin;
    cfg.rtu.rePin = rePin;
    cfg.rtu.serial.dataBits = 8;
    cfg.rtu.serial.parity = SerialParity::None;
    cfg.rtu.serial.stopBits = 2;
}

void applyTcpDefaults(ModbusConfig& cfg) {
    const uint8_t mac[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
    const uint8_t ip[4] = {192, 168, 58, 10};
    const uint8_t gateway[4] = {192, 168, 58, 1};
    const uint8_t subnet[4] = {255, 255, 255, 0};
    const uint8_t dns[4] = {192, 168, 58, 1};

    std::memcpy(cfg.tcp.mac, mac, sizeof(mac));
    std::memcpy(cfg.tcp.ip, ip, sizeof(ip));
    std::memcpy(cfg.tcp.gateway, gateway, sizeof(gateway));
    std::memcpy(cfg.tcp.subnet, subnet, sizeof(subnet));
    std::memcpy(cfg.tcp.dns, dns, sizeof(dns));
    cfg.tcp.port = 502;
    cfg.unitId = 1;
}

}  // namespace

namespace DefaultConfigs {

ModbusConfig rtu(int txPin, int dePin, int rePin) {
    ModbusConfig cfg;
    applyRtuDefaults(cfg, txPin, dePin, rePin);
    return cfg;
}

ModbusConfig tcp() {
    ModbusConfig cfg;
    applyTcpDefaults(cfg);
    return cfg;
}

ModbusConfig dual(int txPin, int dePin, int rePin) {
    ModbusConfig cfg;
    applyRtuDefaults(cfg, txPin, dePin, rePin);
    applyTcpDefaults(cfg);
    return cfg;
}

}  // namespace DefaultConfigs
