#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include <vector>

#include "network_controller/network_controller.h"

static NetworkController controller;
static PacketBuilder builder;

static std::vector<PteryxCommand> stackCommands;
static std::vector<PteryxCommand> moduleCommands;
static std::vector<uint8_t> actuatorPayload;

void setUp(void) {
    stackCommands.clear();
    moduleCommands.clear();
    actuatorPayload.clear();

    controller.registerCommandPacketCallback(
        PTERYX_STACK_MODULE_ID,
        [](PteryxCommand command) { stackCommands.push_back(command); });
    controller.registerCommandPacketCallback(
        3, [](PteryxCommand command) { moduleCommands.push_back(command); });
    controller.registerActuatorPacketCallback(
        3, [](const uint8_t* payload, size_t size) {
            actuatorPayload.assign(payload, payload + size);
        });
}
void tearDown(void) {}

void receive(PteryxPacketType type, uint8_t stackId, uint8_t moduleId,
             const std::vector<uint8_t>& payload) {
    const uint8_t* packet;
    size_t packetSize;
    TEST_ASSERT_TRUE(builder.buildPteryxPacket(
        {type, stackId, moduleId, static_cast<uint16_t>(payload.size())},
        payload.data(), packet, packetSize));
    controller.receivePacket(packet, packetSize);
}

void test_routes_commands_by_module() {
    receive(PteryxPacketType::COMMAND, 0, PTERYX_STACK_MODULE_ID, {0});
    TEST_ASSERT_EQUAL_size_t(1, stackCommands.size());
    TEST_ASSERT_TRUE(stackCommands[0] == PteryxCommand::PING);
    TEST_ASSERT_EQUAL_size_t(0, moduleCommands.size());

    receive(PteryxPacketType::COMMAND, 0, 3, {1});
    TEST_ASSERT_EQUAL_size_t(1, stackCommands.size());
    TEST_ASSERT_EQUAL_size_t(1, moduleCommands.size());
    TEST_ASSERT_TRUE(moduleCommands[0] == PteryxCommand::PONG);
}

void test_routes_actuator_payload() {
    const std::vector<uint8_t> payload = {1, 2, 3};
    receive(PteryxPacketType::ACTUATOR, 0, 3, payload);
    TEST_ASSERT_TRUE(actuatorPayload == payload);
    TEST_ASSERT_EQUAL_size_t(0, moduleCommands.size());
}

void test_ignores_other_stacks() {
    receive(PteryxPacketType::COMMAND, 1, PTERYX_STACK_MODULE_ID, {0});
    TEST_ASSERT_EQUAL_size_t(0, stackCommands.size());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_routes_commands_by_module);
    RUN_TEST(test_routes_actuator_payload);
    RUN_TEST(test_ignores_other_stacks);
    return UNITY_END();
}
