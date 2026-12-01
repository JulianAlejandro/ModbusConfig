#include "sources/ModbusConfigCsvParser.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/SerialFormatCodec.h"

namespace {

constexpr size_t LINE_BUFFER_SIZE = 192;

void setError(CsvParseResult& result, const char* format, ...) {
    result.ok = false;

    va_list args;
    va_start(args, format);
    std::vsnprintf(result.message, sizeof(result.message), format, args);
    va_end(args);
}

void trim(char* text) {
    if (text == nullptr) {
        return;
    }

    char* start = text;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') {
        ++start;
    }

    if (start != text) {
        std::memmove(text, start, std::strlen(start) + 1);
    }

    size_t len = std::strlen(text);
    while (len > 0) {
        const char c = text[len - 1];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            text[--len] = '\0';
        } else {
            break;
        }
    }
}

bool parseLongStrict(const char* text, long& out) {
    if (text == nullptr || text[0] == '\0') {
        return false;
    }

    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (end == text || *end != '\0') {
        return false;
    }

    out = value;
    return true;
}

bool parseULongStrict(const char* text, unsigned long& out) {
    if (text == nullptr || text[0] == '\0' || text[0] == '-') {
        return false;
    }

    char* end = nullptr;
    const unsigned long value = std::strtoul(text, &end, 10);
    if (end == text || *end != '\0') {
        return false;
    }

    out = value;
    return true;
}

bool parseIp(const char* text, uint8_t out[4]) {
    int a = 0;
    int b = 0;
    int c = 0;
    int d = 0;
    int consumed = 0;

    if (std::sscanf(text, "%d.%d.%d.%d%n", &a, &b, &c, &d, &consumed) != 4) {
        return false;
    }
    if (text[consumed] != '\0') {
        return false;
    }
    if (a < 0 || a > 255 || b < 0 || b > 255 ||
        c < 0 || c > 255 || d < 0 || d > 255) {
        return false;
    }

    out[0] = static_cast<uint8_t>(a);
    out[1] = static_cast<uint8_t>(b);
    out[2] = static_cast<uint8_t>(c);
    out[3] = static_cast<uint8_t>(d);
    return true;
}

bool parseMac(const char* text, uint8_t out[6]) {
    int m[6] = {0};
    int consumed = 0;

    if (std::sscanf(text, "%x:%x:%x:%x:%x:%x%n",
                    &m[0], &m[1], &m[2], &m[3], &m[4], &m[5], &consumed) != 6) {
        return false;
    }
    if (text[consumed] != '\0') {
        return false;
    }

    for (int i = 0; i < 6; ++i) {
        if (m[i] < 0 || m[i] > 255) {
            return false;
        }
        out[i] = static_cast<uint8_t>(m[i]);
    }
    return true;
}

bool resolvePin(const char* text, const CsvParserContext& ctx, int& out) {
    if (std::strcmp(text, "RS485_TX") == 0) {
        out = ctx.rs485TxPin;
        return true;
    }
    if (std::strcmp(text, "RS485_DE") == 0) {
        out = ctx.rs485DePin;
        return true;
    }
    if (std::strcmp(text, "RS485_RE") == 0) {
        out = ctx.rs485RePin;
        return true;
    }

    long value = 0;
    if (!parseLongStrict(text, value)) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

bool applyKey(const char* key, const char* value,
              const CsvParserContext& ctx, CsvParseResult& result) {
    ModbusConfig& cfg = result.config;

    if (std::strcmp(key, "baudrate") == 0) {
        unsigned long v = 0;
        if (!parseULongStrict(value, v) || v > 0xFFFFFFFFUL) {
            setError(result, "CSV: baudrate invalido: '%s'", value);
            return false;
        }
        cfg.rtu.baudrate = static_cast<uint32_t>(v);
    } else if (std::strcmp(key, "txPin") == 0) {
        if (!resolvePin(value, ctx, cfg.rtu.txPin)) {
            setError(result, "CSV: txPin invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "dePin") == 0) {
        if (!resolvePin(value, ctx, cfg.rtu.dePin)) {
            setError(result, "CSV: dePin invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "rePin") == 0) {
        if (!resolvePin(value, ctx, cfg.rtu.rePin)) {
            setError(result, "CSV: rePin invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "RTU Config") == 0) {
        if (!parseSerialFormatName(value, cfg.rtu.serial)) {
            setError(result, "CSV: RTU Config invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "mac address") == 0) {
        if (!parseMac(value, cfg.tcp.mac)) {
            setError(result, "CSV: MAC invalida: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "IP address") == 0) {
        if (!parseIp(value, cfg.tcp.ip)) {
            setError(result, "CSV: IP invalida: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "gateway") == 0) {
        if (!parseIp(value, cfg.tcp.gateway)) {
            setError(result, "CSV: gateway invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "subnet") == 0) {
        if (!parseIp(value, cfg.tcp.subnet)) {
            setError(result, "CSV: subnet invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "dns") == 0) {
        if (!parseIp(value, cfg.tcp.dns)) {
            setError(result, "CSV: dns invalido: '%s'", value);
            return false;
        }
    } else if (std::strcmp(key, "port") == 0) {
        unsigned long v = 0;
        if (!parseULongStrict(value, v) || v > 65535UL) {
            setError(result, "CSV: port invalido: '%s'", value);
            return false;
        }
        cfg.tcp.port = static_cast<uint16_t>(v);
    } else if (std::strcmp(key, "Slave ID") == 0) {
        unsigned long v = 0;
        if (!parseULongStrict(value, v) || v > 255UL) {
            setError(result, "CSV: Slave ID invalido: '%s'", value);
            return false;
        }
        cfg.unitId = static_cast<uint8_t>(v);
    } else {
        return true;  // clave desconocida: se ignora
    }

    ++result.appliedKeys;
    return true;
}

}  // namespace

CsvParseResult parseModbusConfigCsv(const char* text,
                                    size_t length,
                                    const CsvParserContext& ctx) {
    CsvParseResult result;
    result.ok = true;
    result.config = ctx.defaults;
    result.appliedKeys = 0;

    if (text == nullptr) {
        setError(result, "CSV: puntero nulo");
        return result;
    }

    size_t i = 0;
    if (length >= 3 &&
        static_cast<uint8_t>(text[0]) == 0xEF &&
        static_cast<uint8_t>(text[1]) == 0xBB &&
        static_cast<uint8_t>(text[2]) == 0xBF) {
        i = 3;  // BOM UTF-8
    }

    while (i < length) {
        const size_t start = i;
        while (i < length && text[i] != '\n') {
            ++i;
        }
        const size_t lineLength = i - start;
        if (i < length && text[i] == '\n') {
            ++i;
        }

        if (lineLength >= LINE_BUFFER_SIZE) {
            setError(result, "CSV: linea demasiado larga");
            return result;
        }

        char line[LINE_BUFFER_SIZE];
        std::memcpy(line, text + start, lineLength);
        line[lineLength] = '\0';
        trim(line);

        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        char* firstSep = std::strchr(line, ';');
        if (firstSep == nullptr) {
            continue;
        }
        *firstSep = '\0';

        char* key = line;
        trim(key);

        char* value = firstSep + 1;
        char* secondSep = std::strchr(value, ';');
        if (secondSep != nullptr) {
            *secondSep = '\0';
        }
        trim(value);

        if (key[0] == '\0') {
            continue;
        }

        if (!applyKey(key, value, ctx, result)) {
            return result;
        }
    }

    return result;
}
