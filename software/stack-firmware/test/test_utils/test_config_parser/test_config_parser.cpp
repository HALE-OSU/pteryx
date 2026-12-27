#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include "utils/config_parser/config_parser.h"

void setUp(void) {}
void tearDown(void) {}

static bool parses(const std::string& json) {
    StackConfig config;
    return ConfigParser::parse(json, config);
}

static bool parsesModules(const std::string& modules) {
    return parses("{\"stack_id\": 1, \"modules\": [" + modules + "]}");
}

void test_parses_stack() {
    StackConfig config;
    TEST_ASSERT_TRUE(ConfigParser::parse(
        "{\"stack_id\": 7, \"modules\": ["
        "{\"id\": 1, \"type\": \"LIMIT_SWITCH\"},"
        "{\"id\": 4, \"type\": \"LIMIT_SWITCH\", \"update_rate_hz\": 100,"
        " \"channels\": [{\"inverted\": true}]}]}",
        config));
    TEST_ASSERT_EQUAL_UINT8(7, config.stackId);
    TEST_ASSERT_EQUAL_size_t(2, config.modules.size());
    TEST_ASSERT_EQUAL_UINT8(1, config.modules[0]->getId());
    TEST_ASSERT_EQUAL_UINT8(4, config.modules[1]->getId());

    uint8_t payload;
    config.modules[1]->run();
    TEST_ASSERT_EQUAL_size_t(
        1, config.modules[1]->generateSensorPacket(&payload, 1));
    TEST_ASSERT_EQUAL_HEX8(0x01, payload);
}

void test_rejects_invalid_stacks() {
    TEST_ASSERT_TRUE(parses("{\"stack_id\": 254, \"modules\": []}"));
    TEST_ASSERT_FALSE(parses(""));
    TEST_ASSERT_FALSE(parses("HELLO, WORLD"));
    TEST_ASSERT_FALSE(parses("{\"stack_id\": 1, \"modules\": ["));
    TEST_ASSERT_FALSE(parses("{\"stack_id\": 1}"));
    TEST_ASSERT_FALSE(parses("{\"modules\": []}"));
    TEST_ASSERT_FALSE(parses("{\"stack_id\": 255, \"modules\": []}"));
    TEST_ASSERT_FALSE(parses("{\"stack_id\": 256, \"modules\": []}"));
    TEST_ASSERT_FALSE(parses("{\"stack_id\": -1, \"modules\": []}"));
}

void test_rejects_invalid_modules() {
    const std::string type = "\"type\": \"LIMIT_SWITCH\"";
    TEST_ASSERT_TRUE(parsesModules("{\"id\": 1, " + type + "}"));
    TEST_ASSERT_FALSE(parsesModules("5"));
    TEST_ASSERT_FALSE(parsesModules("{" + type + "}"));
    TEST_ASSERT_FALSE(parsesModules("{\"id\": 0, " + type + "}"));
    TEST_ASSERT_FALSE(parsesModules("{\"id\": 255, " + type + "}"));
    TEST_ASSERT_FALSE(parsesModules("{\"id\": 1}"));
    TEST_ASSERT_FALSE(parsesModules("{\"id\": 1, \"type\": \"UNKNOWN\"}"));
    TEST_ASSERT_FALSE(parsesModules("{\"id\": 1, " + type + "}, {\"id\": 1, " +
                                    type + "}"));
    for (std::string rate : {"0", "-1", "1001", "100000", "\"fast\""}) {
        TEST_ASSERT_FALSE(parsesModules("{\"id\": 1, " + type +
                                        ", \"update_rate_hz\": " + rate + "}"));
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_parses_stack);
    RUN_TEST(test_rejects_invalid_stacks);
    RUN_TEST(test_rejects_invalid_modules);
    return UNITY_END();
}
