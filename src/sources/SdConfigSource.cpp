#include "sources/SdConfigSource.h"

#include <cstring>

SdConfigSource::SdConfigSource(ITextFileReader& reader,
                               const char* path,
                               const CsvParserContext& ctx)
    : _reader(reader), _path(path), _ctx(ctx) {}

void SdConfigSource::copyMessage(char* dst, size_t dstLen, const char* message) {
    if (dst == nullptr || dstLen == 0) {
        return;
    }

    if (message == nullptr) {
        message = "";
    }

    std::strncpy(dst, message, dstLen - 1);
    dst[dstLen - 1] = '\0';
}

ConfigSourceResult SdConfigSource::load() {
    ConfigSourceResult result;

    if (_path == nullptr || _path[0] == '\0') {
        copyMessage(result.message, sizeof(result.message), "SD: ruta de CSV vacia");
        return result;
    }

    if (!_reader.exists(_path)) {
        copyMessage(result.message, sizeof(result.message), "SD: CSV no encontrado");
        return result;
    }

    char buffer[MAX_CSV_BYTES];
    size_t length = 0;

    if (!_reader.readAll(_path, buffer, sizeof(buffer), length)) {
        copyMessage(result.message, sizeof(result.message), "SD: fallo de lectura");
        return result;
    }

    CsvParseResult parsed = parseModbusConfigCsv(buffer, length, _ctx);
    if (!parsed.ok) {
        copyMessage(result.message, sizeof(result.message), parsed.message);
        return result;
    }

    if (parsed.appliedKeys == 0) {
        copyMessage(result.message, sizeof(result.message), "SD: CSV sin claves reconocidas");
        return result;
    }

    result.ok = true;
    result.config = parsed.config;
    return result;
}
