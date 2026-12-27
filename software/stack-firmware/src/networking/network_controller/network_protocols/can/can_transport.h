#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

#include "can_bus/can_bus.h"
#include "network_controller/packet_builder/packet.h"

// The first byte of every frame is a sequence byte, the rest is packet data
constexpr size_t CAN_FRAME_DATA_SIZE = CAN_FRAME_SIZE - 1;
constexpr uint8_t CAN_FIRST_FRAME_FLAG = 0x80;
constexpr uint8_t CAN_SEQUENCE_MASK = 0x7F;

// Room for one maximum size packet plus some smaller ones
constexpr size_t CAN_TX_QUEUE_SIZE =
    MAX_PTERYX_PACKET_SIZE / CAN_FRAME_DATA_SIZE + 64;

constexpr uint32_t CAN_TX_TIMEOUT_MS = 500;

/** Sends and receives Pteryx packets as a series of CAN FD frames */
class CanTransport {
   private:
    struct PartialPacket {
        std::vector<uint8_t> data;
        size_t size = 0;  // 0 when no packet is being received
        uint8_t nextSequence = 0;
    };

    CanBus bus;

    CanFrame txQueue[CAN_TX_QUEUE_SIZE];
    size_t txHead = 0;
    size_t txCount = 0;
    uint32_t lastWriteTime = 0;

    std::map<uint16_t, PartialPacket> partialPackets;  // By CAN ID

   public:
    using PacketFilter = std::function<bool(const pteryx_packet_header_t&)>;
    using PacketCallback = std::function<void(const uint8_t*, size_t)>;

    void setup();

    /** Queues a packet. Returns false if there is no room for it. */
    bool send(uint8_t senderId, const uint8_t* packet, size_t packetSize);

    /** Sends queued frames without blocking. Returns false if the bus stopped
     * accepting frames, in which case all queued frames are discarded. */
    bool transmit();

    /** Passes every completed packet that the filter accepts to onPacket.
     * Returns false if any packet was dropped because of a missing frame. */
    bool receive(const PacketFilter& filter, const PacketCallback& onPacket);

   private:
    bool receiveFrame(const CanFrame& frame, const PacketFilter& filter,
                      const PacketCallback& onPacket);
};
