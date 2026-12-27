#undef UNITY_INCLUDE_CONFIG_H
#include <unity.h>

#include <chrono>
#include <thread>
#include <vector>

#include "network_controller/network_protocols/can/can_transport.h"
#include "network_controller/packet_builder/packet_builder.h"

using Bytes = std::vector<uint8_t>;

static CanTransport sender;
static CanTransport receiver;
static CanBus rawBus;
static PacketBuilder builder;
static std::vector<Bytes> received;

static bool acceptAll(const pteryx_packet_header_t&) {
    return true;
}

static void onPacket(const uint8_t* packet, size_t size) {
    received.push_back(Bytes(packet, packet + size));
}

static bool receive() {
    return receiver.receive(acceptAll, onPacket);
}

static Bytes build(PteryxPacketType type, size_t payloadSize,
                   uint8_t moduleId = 1) {
    Bytes payload(payloadSize);
    for (size_t i = 0; i < payloadSize; i++) payload[i] = i * 7;

    const uint8_t* packet;
    size_t packetSize;
    TEST_ASSERT_TRUE(builder.buildPteryxPacket(
        {type, 1, moduleId, static_cast<uint16_t>(payloadSize)}, payload.data(),
        packet, packetSize));
    return Bytes(packet, packet + packetSize);
}

static std::vector<CanFrame> readRawFrames() {
    std::vector<CanFrame> frames;
    CanFrame frame;
    while (rawBus.read(frame)) frames.push_back(frame);
    return frames;
}

/** Splits a packet into the frames that would go on the bus */
static std::vector<CanFrame> toFrames(uint8_t senderId, const Bytes& packet) {
    TEST_ASSERT_TRUE(sender.send(senderId, packet.data(), packet.size()));
    TEST_ASSERT_TRUE(sender.transmit());
    receiver.receive([](const pteryx_packet_header_t&) { return false; },
                     onPacket);
    return readRawFrames();
}

void setUp(void) {
    CanBus::connected = true;
    receive();
    readRawFrames();
    received.clear();
}
void tearDown(void) {}

void test_ping_frame_bytes() {
    const Bytes ping = {0x02, 0x00, 0xFF, 0x01, 0x00, 0x00, 0xC3, 0xF9};
    const std::vector<CanFrame> frames = toFrames(0xFF, ping);

    // 9 bytes, padded to the next CAN FD frame size
    const uint8_t expected[12] = {0x80, 0x02, 0x00, 0xFF, 0x01, 0x00,
                                  0x00, 0xC3, 0xF9, 0x00, 0x00, 0x00};
    TEST_ASSERT_EQUAL_size_t(1, frames.size());
    TEST_ASSERT_EQUAL_HEX16(0x1FF, frames[0].id);
    TEST_ASSERT_EQUAL_UINT8(12, frames[0].size);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, frames[0].data, 12);
}

void test_can_ids() {
    TEST_ASSERT_EQUAL_HEX16(
        0x005, toFrames(5, build(PteryxPacketType::ACTUATOR, 1))[0].id);
    TEST_ASSERT_EQUAL_HEX16(
        0x105, toFrames(5, build(PteryxPacketType::COMMAND, 1))[0].id);
    TEST_ASSERT_EQUAL_HEX16(
        0x205, toFrames(5, build(PteryxPacketType::SENSOR, 1))[0].id);
}

void test_round_trip_of_all_sizes() {
    std::vector<size_t> sizes = {8126, 32768, MAX_PACKET_PAYLOAD_SIZE};
    for (size_t size = 0; size < 200; size++) sizes.push_back(size);

    for (size_t size : sizes) {
        received.clear();
        const Bytes packet = build(PteryxPacketType::SENSOR, size);
        TEST_ASSERT_TRUE(sender.send(1, packet.data(), packet.size()));
        TEST_ASSERT_TRUE(sender.transmit());
        TEST_ASSERT_TRUE(receive());
        TEST_ASSERT_EQUAL_size_t(1, received.size());
        TEST_ASSERT_TRUE(received[0] == packet);
    }
}

void test_interleaved_senders_and_types() {
    const Bytes a = build(PteryxPacketType::SENSOR, 300, 1);
    const Bytes b = build(PteryxPacketType::SENSOR, 300, 2);
    const Bytes c = build(PteryxPacketType::COMMAND, 300, 3);
    const std::vector<CanFrame> framesA = toFrames(1, a);
    const std::vector<CanFrame> framesB = toFrames(2, b);
    const std::vector<CanFrame> framesC = toFrames(1, c);

    for (size_t i = 0; i < framesA.size(); i++) {
        rawBus.write(framesA[i]);
        rawBus.write(framesB[i]);
        rawBus.write(framesC[i]);
    }

    TEST_ASSERT_TRUE(receive());
    TEST_ASSERT_EQUAL_size_t(3, received.size());
    TEST_ASSERT_TRUE(received[0] == a);
    TEST_ASSERT_TRUE(received[1] == b);
    TEST_ASSERT_TRUE(received[2] == c);
}

void test_drops_packet_with_any_missing_frame() {
    const Bytes packet = build(PteryxPacketType::SENSOR, 300);
    const std::vector<CanFrame> frames = toFrames(1, packet);

    for (size_t missing = 0; missing < frames.size(); missing++) {
        received.clear();
        for (size_t i = 0; i < frames.size(); i++) {
            if (i != missing) rawBus.write(frames[i]);
        }
        receive();
        TEST_ASSERT_EQUAL_size_t(0, received.size());

        // The next packet is not affected
        for (const CanFrame& frame : frames) rawBus.write(frame);
        receive();
        TEST_ASSERT_EQUAL_size_t(1, received.size());
        TEST_ASSERT_TRUE(received[0] == packet);
    }
}

void test_reports_lost_and_reordered_frames() {
    std::vector<CanFrame> frames =
        toFrames(1, build(PteryxPacketType::SENSOR, 300));

    rawBus.write(frames[0]);
    rawBus.write(frames[2]);
    TEST_ASSERT_FALSE(receive());

    rawBus.write(frames[0]);
    TEST_ASSERT_TRUE(receive());
    rawBus.write(frames[0]);
    TEST_ASSERT_FALSE(receive());

    // Clears the packet that was just started
    rawBus.write(frames[4]);
    TEST_ASSERT_FALSE(receive());
    TEST_ASSERT_EQUAL_size_t(0, received.size());
}

void test_ignores_unknown_frames() {
    CanFrame frame = {0x123, 0, {0}};
    rawBus.write(frame);
    frame.size = 8;
    rawBus.write(frame);
    TEST_ASSERT_TRUE(receive());
    TEST_ASSERT_EQUAL_size_t(0, received.size());
}

void test_filter_skips_packets() {
    const Bytes packet = build(PteryxPacketType::SENSOR, 300);
    sender.send(1, packet.data(), packet.size());
    sender.transmit();
    TEST_ASSERT_TRUE(receiver.receive(
        [](const pteryx_packet_header_t& header) {
            return header.moduleId == 2;
        },
        onPacket));
    TEST_ASSERT_EQUAL_size_t(0, received.size());
}

void test_full_queue_rejects_whole_packets() {
    CanBus::connected = false;
    static CanTransport transport;
    const Bytes packet = build(PteryxPacketType::SENSOR, 300);

    size_t accepted = 0;
    while (transport.send(1, packet.data(), packet.size())) accepted++;
    TEST_ASSERT_EQUAL_size_t(CAN_TX_QUEUE_SIZE / 5, accepted);

    CanBus::connected = true;
    TEST_ASSERT_TRUE(transport.transmit());
    TEST_ASSERT_TRUE(receive());
    TEST_ASSERT_EQUAL_size_t(accepted, received.size());
}

void test_discards_old_packets_when_bus_is_down() {
    const Bytes packet = build(PteryxPacketType::ACTUATOR, 4);

    toFrames(1, packet);
    CanBus::connected = false;
    sender.send(1, packet.data(), packet.size());
    TEST_ASSERT_TRUE(sender.transmit());
    std::this_thread::sleep_for(
        std::chrono::milliseconds(CAN_TX_TIMEOUT_MS + 50));
    TEST_ASSERT_FALSE(sender.transmit());

    CanBus::connected = true;
    TEST_ASSERT_TRUE(sender.transmit());
    receive();
    TEST_ASSERT_EQUAL_size_t(0, received.size());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_ping_frame_bytes);
    RUN_TEST(test_can_ids);
    RUN_TEST(test_round_trip_of_all_sizes);
    RUN_TEST(test_interleaved_senders_and_types);
    RUN_TEST(test_drops_packet_with_any_missing_frame);
    RUN_TEST(test_reports_lost_and_reordered_frames);
    RUN_TEST(test_ignores_unknown_frames);
    RUN_TEST(test_filter_skips_packets);
    RUN_TEST(test_full_queue_rejects_whole_packets);
    RUN_TEST(test_discards_old_packets_when_bus_is_down);
    return UNITY_END();
}
