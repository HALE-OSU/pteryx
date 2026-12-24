#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include <vector>

#include "network_controller/packet_builder/crc16.h"
#include "network_controller/packet_builder/packet_builder.h"

void setUp(void) {}
void tearDown(void) {}

/** The standard check value for CRC-16/CCITT-FALSE. If this passes, the
 * dashboard can verify Pteryx packets with any off-the-shelf implementation of
 * the same algorithm. */
void test_crc16_check_value() {
    const char* check = "123456789";
    TEST_ASSERT_EQUAL_HEX16(
        0x29B1, crc16CcittFalse(reinterpret_cast<const uint8_t*>(check), 9));
}

void test_crc16_empty_input_is_the_seed() {
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, crc16CcittFalse(nullptr, 0));
}

/** Checksumming a block in two calls must match checksumming it in one. */
void test_crc16_is_resumable() {
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>("123456789");

    uint16_t partial = crc16CcittFalse(bytes, 4);
    TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16CcittFalse(bytes + 4, 5, partial));
}

/** The header is memcpy'd straight onto the wire, so padding would corrupt
 * every field after it. */
void test_header_has_no_padding() {
    TEST_ASSERT_EQUAL_size_t(5, sizeof(pteryx_packet_header_t));
    TEST_ASSERT_EQUAL_size_t(5, PTERYX_PACKET_HEADER_SIZE);
}

/** Pins down the exact bytes that go on the wire. */
void test_builds_expected_wire_format() {
    PacketBuilder builder;

    const uint8_t payload[] = {0xDE, 0xAD, 0xBE, 0xEF};

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::SENSOR;
    header.stackId = 0x11;
    header.moduleId = 0x22;
    header.payloadSize = sizeof(payload);

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    TEST_ASSERT_TRUE(
        builder.buildPteryxPacket(header, payload, packet, packetSize));

    TEST_ASSERT_EQUAL_size_t(
        PTERYX_PACKET_HEADER_SIZE + sizeof(payload) + PTERYX_PACKET_CRC_SIZE,
        packetSize);

    // Header
    TEST_ASSERT_EQUAL_HEX8(0x00, packet[0]);  // SENSOR
    TEST_ASSERT_EQUAL_HEX8(0x11, packet[1]);  // stackId
    TEST_ASSERT_EQUAL_HEX8(0x22, packet[2]);  // moduleId
    TEST_ASSERT_EQUAL_HEX8(0x04, packet[3]);  // payloadSize, little-endian
    TEST_ASSERT_EQUAL_HEX8(0x00, packet[4]);

    // Payload
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload, packet + PTERYX_PACKET_HEADER_SIZE,
                                  sizeof(payload));

    // CRC covers the header and the payload together, and is little-endian
    const size_t checksummedSize = PTERYX_PACKET_HEADER_SIZE + sizeof(payload);
    const uint16_t expectedCrc = crc16CcittFalse(packet, checksummedSize);
    TEST_ASSERT_EQUAL_HEX8(expectedCrc & 0xFF, packet[checksummedSize]);
    TEST_ASSERT_EQUAL_HEX8(expectedCrc >> 8, packet[checksummedSize + 1]);
}

/** payloadSize is written as two bytes, so it has to survive values that do not
 * fit in one. */
void test_multibyte_payload_size_is_little_endian() {
    PacketBuilder builder;

    std::vector<uint8_t> payload(0x0123, 0xAB);

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::ACTUATOR;
    header.stackId = 0;
    header.moduleId = 0;
    header.payloadSize = static_cast<uint16_t>(payload.size());

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    TEST_ASSERT_TRUE(
        builder.buildPteryxPacket(header, payload.data(), packet, packetSize));

    TEST_ASSERT_EQUAL_HEX8(0x23, packet[3]);
    TEST_ASSERT_EQUAL_HEX8(0x01, packet[4]);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload.data(),
                                  packet + PTERYX_PACKET_HEADER_SIZE,
                                  payload.size());
}

/** A command packet carries no payload beyond its command code, and a sensor
 * packet may legitimately have nothing to report. */
void test_builds_empty_payload_with_null_pointer() {
    PacketBuilder builder;

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::COMMAND;
    header.stackId = 7;
    header.moduleId = PTERYX_STACK_MODULE_ID;
    header.payloadSize = 0;

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    TEST_ASSERT_TRUE(
        builder.buildPteryxPacket(header, nullptr, packet, packetSize));

    TEST_ASSERT_EQUAL_size_t(PTERYX_PACKET_HEADER_SIZE + PTERYX_PACKET_CRC_SIZE,
                             packetSize);
    TEST_ASSERT_EQUAL_HEX8(0x02, packet[0]);  // COMMAND
    TEST_ASSERT_EQUAL_HEX8(0xFF, packet[2]);  // PTERYX_STACK_MODULE_ID

    const uint16_t expectedCrc =
        crc16CcittFalse(packet, PTERYX_PACKET_HEADER_SIZE);
    TEST_ASSERT_EQUAL_HEX8(expectedCrc & 0xFF, packet[5]);
    TEST_ASSERT_EQUAL_HEX8(expectedCrc >> 8, packet[6]);
}

/** The largest payload the header can describe must still fit in the builder's
 * buffer alongside the header and the CRC. */
void test_builds_maximum_size_payload() {
    PacketBuilder builder;

    std::vector<uint8_t> payload(MAX_PACKET_PAYLOAD_SIZE, 0x5A);

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::SENSOR;
    header.stackId = 0;
    header.moduleId = 0;
    header.payloadSize = static_cast<uint16_t>(payload.size());

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    TEST_ASSERT_TRUE(
        builder.buildPteryxPacket(header, payload.data(), packet, packetSize));

    TEST_ASSERT_EQUAL_size_t(MAX_PTERYX_PACKET_SIZE, packetSize);
    TEST_ASSERT_EQUAL_HEX8(0x5A, packet[PTERYX_PACKET_HEADER_SIZE]);
    TEST_ASSERT_EQUAL_HEX8(0x5A,
                           packet[packetSize - PTERYX_PACKET_CRC_SIZE - 1]);
}

void test_rejects_payload_larger_than_buffer() {
    PacketBuilder builder;

    std::vector<uint8_t> payload(MAX_PACKET_PAYLOAD_SIZE + 1, 0);

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::SENSOR;
    header.stackId = 0;
    header.moduleId = 0;
    header.payloadSize = static_cast<uint16_t>(payload.size());

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    TEST_ASSERT_FALSE(
        builder.buildPteryxPacket(header, payload.data(), packet, packetSize));

    // Nothing was built, so the out parameters must be left alone
    TEST_ASSERT_NULL(packet);
    TEST_ASSERT_EQUAL_size_t(0, packetSize);
}

void test_rejects_null_payload_with_nonzero_size() {
    PacketBuilder builder;

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::SENSOR;
    header.stackId = 0;
    header.moduleId = 0;
    header.payloadSize = 4;

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    TEST_ASSERT_FALSE(
        builder.buildPteryxPacket(header, nullptr, packet, packetSize));

    TEST_ASSERT_NULL(packet);
    TEST_ASSERT_EQUAL_size_t(0, packetSize);
}

/** The buffer is reused, so a second build must not leave any of the first
 * packet visible within the length it reports. */
void test_reuses_buffer_between_builds() {
    PacketBuilder builder;

    const uint8_t longPayload[] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t shortPayload[] = {9};

    pteryx_packet_header_t header;
    header.packetType = PteryxPacketType::SENSOR;
    header.stackId = 0;
    header.moduleId = 0;

    const uint8_t* packet = nullptr;
    size_t packetSize = 0;

    header.payloadSize = sizeof(longPayload);
    TEST_ASSERT_TRUE(
        builder.buildPteryxPacket(header, longPayload, packet, packetSize));

    header.payloadSize = sizeof(shortPayload);
    TEST_ASSERT_TRUE(
        builder.buildPteryxPacket(header, shortPayload, packet, packetSize));

    TEST_ASSERT_EQUAL_size_t(PTERYX_PACKET_HEADER_SIZE + sizeof(shortPayload) +
                                 PTERYX_PACKET_CRC_SIZE,
                             packetSize);
    TEST_ASSERT_EQUAL_HEX8(9, packet[PTERYX_PACKET_HEADER_SIZE]);

    const size_t checksummedSize =
        PTERYX_PACKET_HEADER_SIZE + sizeof(shortPayload);
    const uint16_t expectedCrc = crc16CcittFalse(packet, checksummedSize);
    TEST_ASSERT_EQUAL_HEX8(expectedCrc & 0xFF, packet[checksummedSize]);
    TEST_ASSERT_EQUAL_HEX8(expectedCrc >> 8, packet[checksummedSize + 1]);
}

void run_tests() {
    RUN_TEST(test_crc16_check_value);
    RUN_TEST(test_crc16_empty_input_is_the_seed);
    RUN_TEST(test_crc16_is_resumable);
    RUN_TEST(test_header_has_no_padding);
    RUN_TEST(test_builds_expected_wire_format);
    RUN_TEST(test_multibyte_payload_size_is_little_endian);
    RUN_TEST(test_builds_empty_payload_with_null_pointer);
    RUN_TEST(test_builds_maximum_size_payload);
    RUN_TEST(test_rejects_payload_larger_than_buffer);
    RUN_TEST(test_rejects_null_payload_with_nonzero_size);
    RUN_TEST(test_reuses_buffer_between_builds);
}

int main(void) {
    UNITY_BEGIN();
    run_tests();
    return UNITY_END();
}
