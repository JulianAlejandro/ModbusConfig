#include <unity.h>

#include "core/SerialFormatCodec.h"

namespace {

struct ExpectedFormat {
    const char* name;
    uint8_t dataBits;
    SerialParity parity;
    uint8_t stopBits;
};

const ExpectedFormat kExpectedFormats[] = {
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

void setUp(void) {}

void tearDown(void) {}

void test_all_known_names_parse_and_format(void) {
    for (const ExpectedFormat& expected : kExpectedFormats) {
        SerialFormat format;
        TEST_ASSERT_TRUE(parseSerialFormatName(expected.name, format));
        TEST_ASSERT_EQUAL_UINT8(expected.dataBits, format.dataBits);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(expected.parity),
                                static_cast<uint8_t>(format.parity));
        TEST_ASSERT_EQUAL_UINT8(expected.stopBits, format.stopBits);
        TEST_ASSERT_EQUAL_STRING(expected.name, serialFormatToString(format));
    }
}

void test_invalid_names_are_rejected(void) {
    SerialFormat format;

    TEST_ASSERT_FALSE(parseSerialFormatName(nullptr, format));
    TEST_ASSERT_FALSE(parseSerialFormatName("", format));
    TEST_ASSERT_FALSE(parseSerialFormatName("SERIAL_9N2", format));
    TEST_ASSERT_FALSE(parseSerialFormatName("SERIAL_8X2", format));
    TEST_ASSERT_FALSE(parseSerialFormatName("8N2", format));
    TEST_ASSERT_FALSE(parseSerialFormatName("serial_8n2", format));
}

void test_unknown_format_returns_unknown(void) {
    SerialFormat format;
    format.dataBits = 9;
    format.parity = SerialParity::None;
    format.stopBits = 1;

    TEST_ASSERT_EQUAL_STRING("UNKNOWN", serialFormatToString(format));
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();

    RUN_TEST(test_all_known_names_parse_and_format);
    RUN_TEST(test_invalid_names_are_rejected);
    RUN_TEST(test_unknown_format_returns_unknown);

    return UNITY_END();
}
