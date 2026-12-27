#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include <vector>

#include "network_controller/network_controller.h"

static NetworkController controller;
static PacketBuilder builder;

static std::vector<PteryxCommand> stackCommands;
static std::vector<PteryxCommand> moduleCommands;
static std::vector<uint8_t> commandData;
static std::vector<uint8_t> actuatorPayload;

void setUp(void) {
    stackCommands.clear();
    moduleCommands.clear();
    commandData.clear();
    actuatorPayload.clear();

    controller.registerCommandPacketCallback(
        PTERYX_STACK_MODULE_ID,
        [](PteryxCommand command, const uint8_t* data, size_t size) {
            stackCommands.push_back(command);
            commandData.assign(data, data + size);
        });
    controller.registerCommandPacketCallback(
        3, [](PteryxCommand command, const uint8_t*, size_t) {
            moduleCommands.push_back(command);
        });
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

void test_passes_on_command_data() {
    receive(PteryxPacketType::COMMAND, 0, PTERYX_STACK_MODULE_ID, {2, 7, 8, 9});
    TEST_ASSERT_TRUE(stackCommands[0] == PteryxCommand::SET_CONFIG);
    TEST_ASSERT_TRUE(commandData == std::vector<uint8_t>({7, 8, 9}));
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

void test_stacks_communicate_over_can() {
    static NetworkController other;
    other.setStackId(1);

    const std::vector<uint8_t> sensorData(200, 0x42);
    const uint8_t actuatorData[] = {4, 5};
    static std::vector<uint8_t> received;
    controller.registerSensorPacketCallback(
        1, 9, [](const uint8_t* payload, size_t size) {
            received.assign(payload, payload + size);
        });

    other.sendSensorPacket(8, actuatorData, 2);  // Nobody listens to this one
    other.sendSensorPacket(9, sensorData.data(), sensorData.size());
    other.sendActuatorPacket(0, 3, actuatorData, 2);
    other.sendCommand(0, PTERYX_STACK_MODULE_ID, PteryxCommand::PING);
    other.loop();
    controller.loop();

    TEST_ASSERT_TRUE(received == sensorData);
    TEST_ASSERT_TRUE(actuatorPayload == std::vector<uint8_t>({4, 5}));
    TEST_ASSERT_EQUAL_size_t(1, stackCommands.size());
    TEST_ASSERT_TRUE(stackCommands[0] == PteryxCommand::PING);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_routes_commands_by_module);
    RUN_TEST(test_passes_on_command_data);
    RUN_TEST(test_routes_actuator_payload);
    RUN_TEST(test_ignores_other_stacks);
    RUN_TEST(test_stacks_communicate_over_can);
    return UNITY_END();
}
