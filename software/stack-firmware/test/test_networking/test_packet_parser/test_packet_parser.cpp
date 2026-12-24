#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include <vector>

#include "network_controller/packet_builder/packet_builder.h"
#include "network_controller/packet_builder/packet_parser.h"

void setUp(void) {}
void tearDown(void) {}

// PING for the stack itself, as encoded by the dashboard
const std::vector<uint8_t> PING_PACKET = {0x02, 0x00, 0xFF, 0x01,
                                          0x00, 0x00, 0xC3, 0xF9};

bool parses(const std::vector<uint8_t>& packet) {
    pteryx_packet_header_t header;
    const uint8_t* payload;
    return parsePteryxPacket(packet.data(), packet.size(), header, payload);
}

void test_parses_known_bytes() {
    pteryx_packet_header_t header;
    const uint8_t* payload = nullptr;

    TEST_ASSERT_TRUE(parsePteryxPacket(PING_PACKET.data(), PING_PACKET.size(),
                                       header, payload));
    TEST_ASSERT_TRUE(header.packetType == PteryxPacketType::COMMAND);
    TEST_ASSERT_EQUAL_UINT8(0, header.stackId);
    TEST_ASSERT_EQUAL_UINT8(PTERYX_STACK_MODULE_ID, header.moduleId);
    TEST_ASSERT_EQUAL_UINT16(1, header.payloadSize);
    TEST_ASSERT_EQUAL_UINT8(0, payload[0]);
}

void test_parses_built_packets() {
    static PacketBuilder builder;

    for (size_t size : {size_t(0), size_t(300), MAX_PACKET_PAYLOAD_SIZE}) {
        std::vector<uint8_t> sent(size, 0xA5);
        pteryx_packet_header_t header = {PteryxPacketType::ACTUATOR, 1, 2,
                                         static_cast<uint16_t>(size)};
        const uint8_t* packet;
        size_t packetSize;
        TEST_ASSERT_TRUE(builder.buildPteryxPacket(header, sent.data(), packet,
                                                   packetSize));

        pteryx_packet_header_t parsed;
        const uint8_t* payload;
        TEST_ASSERT_TRUE(
            parsePteryxPacket(packet, packetSize, parsed, payload));
        TEST_ASSERT_EQUAL_MEMORY(&header, &parsed, sizeof(header));
        TEST_ASSERT_TRUE(
            std::vector<uint8_t>(payload, payload + size) == sent);
    }
}

void test_rejects_wrong_length() {
    for (size_t size = 0; size < PING_PACKET.size(); size++) {
        TEST_ASSERT_FALSE(parses({PING_PACKET.begin(),
                                  PING_PACKET.begin() + size}));
    }

    std::vector<uint8_t> tooLong = PING_PACKET;
    tooLong.push_back(0);
    TEST_ASSERT_FALSE(parses(tooLong));
}

void test_rejects_any_corrupted_byte() {
    for (size_t i = 0; i < PING_PACKET.size(); i++) {
        std::vector<uint8_t> packet = PING_PACKET;
        packet[i] ^= 0x01;
        TEST_ASSERT_FALSE(parses(packet));
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_parses_known_bytes);
    RUN_TEST(test_parses_built_packets);
    RUN_TEST(test_rejects_wrong_length);
    RUN_TEST(test_rejects_any_corrupted_byte);
    return UNITY_END();
}
