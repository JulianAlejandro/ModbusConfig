#pragma once

#include <cstddef>

#include "core/ModbusConfig.h"

struct CsvParserContext {
    ModbusConfig defaults{};
    int rs485TxPin = -1;
    int rs485DePin = -1;
    int rs485RePin = -1;
};

struct CsvParseResult {
    bool ok = false;
    ModbusConfig config{};
    int appliedKeys = 0;
    char message[96] = {0};
};

CsvParseResult parseModbusConfigCsv(const char* text,
                                    size_t length,
                                    const CsvParserContext& ctx);
