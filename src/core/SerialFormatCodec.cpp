#include "core/SerialFormatCodec.h"

#include <cstring>

namespace {

struct SerialEntry {
    const char* name;
    uint8_t dataBits;
    SerialParity parity;
    uint8_t stopBits;
};

const SerialEntry kSerialEntries[] = {
    {"SERIAL_5N1", 5, SerialParity::None, 1},
    {"SERIAL_6N1", 6, SerialParity::None, 1},
    {"SERIAL_7N1", 7, SerialParity::None, 1},
    {"SERIAL_8N1", 8, SerialParity::None, 1},
    {"SERIAL_5N2", 5, SerialParity::None, 2},
    {"SERIAL_6N2", 6, SerialParity::None, 2},
    {"SERIAL_7N2", 7, SerialParity::None, 2},
    {"SERIAL_8N2", 8, SerialParity::None, 2},
    {"SERIAL_5E1", 5, SerialParity::Even, 1},
    {"SERIAL_6E1", 6, SerialParity::Even, 1},
    {"SERIAL_7E1", 7, SerialParity::Even, 1},
    {"SERIAL_8E1", 8, SerialParity::Even, 1},
    {"SERIAL_5E2", 5, SerialParity::Even, 2},
    {"SERIAL_6E2", 6, SerialParity::Even, 2},
    {"SERIAL_7E2", 7, SerialParity::Even, 2},
    {"SERIAL_8E2", 8, SerialParity::Even, 2},
    {"SERIAL_5O1", 5, SerialParity::Odd, 1},
    {"SERIAL_6O1", 6, SerialParity::Odd, 1},
    {"SERIAL_7O1", 7, SerialParity::Odd, 1},
    {"SERIAL_8O1", 8, SerialParity::Odd, 1},
    {"SERIAL_5O2", 5, SerialParity::Odd, 2},
    {"SERIAL_6O2", 6, SerialParity::Odd, 2},
    {"SERIAL_7O2", 7, SerialParity::Odd, 2},
    {"SERIAL_8O2", 8, SerialParity::Odd, 2},
};

}  // namespace

bool parseSerialFormatName(const char* name, SerialFormat& out) {
    if (name == nullptr) {
        return false;
    }

    for (const SerialEntry& entry : kSerialEntries) {
        if (std::strcmp(name, entry.name) == 0) {
            out.dataBits = entry.dataBits;
            out.parity = entry.parity;
            out.stopBits = entry.stopBits;
            return true;
        }
    }

    return false;
}

const char* serialFormatToString(const SerialFormat& format) {
    for (const SerialEntry& entry : kSerialEntries) {
        if (format.dataBits == entry.dataBits &&
            format.parity == entry.parity &&
            format.stopBits == entry.stopBits) {
            return entry.name;
        }
    }

    return "UNKNOWN";
}
