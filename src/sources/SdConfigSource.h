#pragma once

#include <cstddef>

#include "core/IConfigSource.h"
#include "sources/ITextFileReader.h"
#include "sources/ModbusConfigCsvParser.h"

class SdConfigSource : public IConfigSource {
public:
    static constexpr size_t MAX_CSV_BYTES = 2048;

    SdConfigSource(ITextFileReader& reader, const char* path, const CsvParserContext& ctx);

    const char* name() const override { return "SD"; }
    ConfigOrigin origin() const override { return ConfigOrigin::Sd; }
    ConfigSourceResult load() override;

private:
    ITextFileReader& _reader;
    const char* _path;
    CsvParserContext _ctx;

    static void copyMessage(char* dst, size_t dstLen, const char* message);
};
