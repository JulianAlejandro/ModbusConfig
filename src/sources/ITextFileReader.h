#pragma once

#include <cstddef>

class ITextFileReader {
public:
    virtual ~ITextFileReader() = default;

    virtual bool exists(const char* path) = 0;
    virtual bool readAll(const char* path, char* buffer, size_t bufferSize, size_t& outLength) = 0;
};
