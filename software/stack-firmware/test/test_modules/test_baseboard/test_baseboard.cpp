#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include <filesystem>
#include <string>
#include <vector>

#include "baseboard/baseboard.h"
#include "network_controller/packet_builder/packet_parser.h"

using Bytes = std::vector<uint8_t>;

struct Packet {
    pteryx_packet_header_t header;
    Bytes payload;
};

/** A module that reports back the last state it was set to */
class FakeSolenoid : public Module {
    Bytes state = {0};

   public:
    FakeSolenoid(uint8_t id) : Module(id, ModuleType::POWER) {}
    void setup() override {}
    void run() override {}
    size_t generateSensorPacket(uint8_t* packetOut, size_t maxSize) override {
        std::copy(state.begin(), state.end(), packetOut);
        return state.size();
    }
    void receiveActuationPacket(const uint8_t* packet, size_t size) override {
        state.assign(packet, packet + size);
    }
};

static const std::string CONFIG =
    "{\"stack_id\": 5, \"modules\": [{\"id\": 1, \"type\": \"LIMIT_SWITCH\", "
    "\"update_rate_hz\": 1, \"channels\": [{}, {\"inverted\": true}]}]}";

static NetworkController network;
static Baseboard baseboard(0, ModuleType::BASEBOARD, network);
static CanTransport computer;
static PacketBuilder builder;

static std::vector<Packet> runStack() {
    baseboard.loop();
    computer.transmit();
    network.loop();
    network.loop();

    std::vector<Packet> packets;
    TEST_ASSERT_TRUE(computer.receive(
        [](const pteryx_packet_header_t&) { return true; },
        [&](const uint8_t* data, size_t size) {
            Packet packet;
            const uint8_t* payload;
            TEST_ASSERT_TRUE(
                parsePteryxPacket(data, size, packet.header, payload));
            packet.payload.assign(payload, payload + packet.header.payloadSize);
            packets.push_back(packet);
        }));
    return packets;
}

static void send(PteryxPacketType type, uint8_t moduleId,
                 const Bytes& payload) {
    const uint8_t* packet;
    size_t size;
    TEST_ASSERT_TRUE(builder.buildPteryxPacket(
        {type, 5, moduleId, static_cast<uint16_t>(payload.size())},
        payload.data(), packet, size));
    TEST_ASSERT_TRUE(computer.send(PTERYX_CONTROL_COMPUTER_ID, packet, size));
}

static Bytes sendCommand(PteryxCommand command, const std::string& data = "") {
    Bytes payload = {static_cast<uint8_t>(command)};
    payload.insert(payload.end(), data.begin(), data.end());
    send(PteryxPacketType::COMMAND, PTERYX_STACK_MODULE_ID, payload);

    for (const Packet& packet : runStack()) {
        if (packet.header.packetType != PteryxPacketType::COMMAND) continue;
        TEST_ASSERT_EQUAL_UINT8(5, packet.header.stackId);
        TEST_ASSERT_EQUAL_UINT8(PTERYX_STACK_MODULE_ID, packet.header.moduleId);
        return packet.payload;
    }
    return {};
}

void setUp(void) {}
void tearDown(void) {}

void test_sends_sensor_data_at_update_rate() {
    const std::vector<Packet> packets = runStack();

    TEST_ASSERT_EQUAL_size_t(1, packets.size());
    TEST_ASSERT_TRUE(packets[0].header.packetType == PteryxPacketType::SENSOR);
    TEST_ASSERT_EQUAL_UINT8(5, packets[0].header.stackId);
    TEST_ASSERT_EQUAL_UINT8(1, packets[0].header.moduleId);
    TEST_ASSERT_TRUE(packets[0].payload == Bytes({0x02}));

    TEST_ASSERT_EQUAL_size_t(0, runStack().size());
}

void test_answers_ping() {
    TEST_ASSERT_TRUE(sendCommand(PteryxCommand::PING) == Bytes({1}));
}

void test_config_commands() {
    std::string config = CONFIG + std::string(20000, ' ');
    TEST_ASSERT_TRUE(sendCommand(PteryxCommand::SET_CONFIG, config) ==
                     Bytes({5, 2}));
    TEST_ASSERT_TRUE(sendCommand(PteryxCommand::SET_CONFIG, "{}") ==
                     Bytes({6, 2}));

    const Bytes reply = sendCommand(PteryxCommand::GET_CONFIG);
    TEST_ASSERT_EQUAL_UINT8(4, reply[0]);
    TEST_ASSERT_TRUE(std::string(reply.begin() + 1, reply.end()) == config);
}

void test_controls_actuator_module() {
    baseboard.addModule(std::unique_ptr<Module>(new FakeSolenoid(2)));
    send(PteryxPacketType::ACTUATOR, 2, {1, 0, 1});
    runStack();

    const std::vector<Packet> packets = runStack();
    TEST_ASSERT_EQUAL_UINT8(2, packets.back().header.moduleId);
    TEST_ASSERT_TRUE(packets.back().payload == Bytes({1, 0, 1}));
}

int main(void) {
    const std::filesystem::path directory =
        std::filesystem::temp_directory_path() / "pteryx_test_baseboard";
    std::filesystem::create_directories(directory);
    std::filesystem::current_path(directory);

    ConfigLoader().writeConfig(CONFIG);
    baseboard.setup();
    network.setup();

    UNITY_BEGIN();
    RUN_TEST(test_sends_sensor_data_at_update_rate);
    RUN_TEST(test_answers_ping);
    RUN_TEST(test_config_commands);
    RUN_TEST(test_controls_actuator_module);
    return UNITY_END();
}
