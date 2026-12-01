#pragma once

#include "core/ModbusConfig.h"

namespace DefaultConfigs {

ModbusConfig rtu(int txPin, int dePin, int rePin);
ModbusConfig tcp();
ModbusConfig dual(int txPin, int dePin, int rePin);

}  // namespace DefaultConfigs
