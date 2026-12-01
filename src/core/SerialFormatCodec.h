#pragma once

#include "core/ModbusConfig.h"

bool parseSerialFormatName(const char* name, SerialFormat& out);
const char* serialFormatToString(const SerialFormat& format);
