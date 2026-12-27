#include "can_transport.h"

#include <algorithm>
#include <cstring>

#include "time/time.h"

// The lowest CAN ID wins when several nodes send at once. The sender ID keeps
// two nodes from ever using the same CAN ID.
static uint16_t getCanId(PteryxPacketType packetType, uint8_t senderId) {
    if (packetType == PteryxPacketType::ACTUATOR) return senderId;
    if (packetType == PteryxPacketType::COMMAND) return 0x100 | senderId;
    return 0x200 | senderId;
}

void CanTransport::setup() {
    bus.setup();
}

bool CanTransport::send(uint8_t senderId, const uint8_t* packet,
                        size_t packetSize) {
    const size_t frameCount =
        (packetSize + CAN_FRAME_DATA_SIZE - 1) / CAN_FRAME_DATA_SIZE;
    if (frameCount > CAN_TX_QUEUE_SIZE - txCount) return false;

    const uint16_t id =
        getCanId(static_cast<PteryxPacketType>(packet[0]), senderId);

    for (size_t i = 0; i < frameCount; i++) {
        const size_t offset = i * CAN_FRAME_DATA_SIZE;
        const size_t size = std::min(CAN_FRAME_DATA_SIZE, packetSize - offset);

        CanFrame& frame = txQueue[(txHead + txCount) % CAN_TX_QUEUE_SIZE];
        frame.id = id;
        frame.size = size + 1;
        frame.data[0] = i == 0 ? CAN_FIRST_FRAME_FLAG : i & CAN_SEQUENCE_MASK;
        memcpy(frame.data + 1, packet + offset, size);
        txCount++;
    }

    return true;
}

bool CanTransport::transmit() {
    while (txCount > 0 && bus.write(txQueue[txHead])) {
        txHead = (txHead + 1) % CAN_TX_QUEUE_SIZE;
        txCount--;
        lastWriteTime = Time::getMillis();
    }

    if (txCount == 0 || Time::getMillis() - lastWriteTime < CAN_TX_TIMEOUT_MS) {
        return true;
    }

    // Old actuator packets must not go out when the bus is reconnected
    bus.cancelWrite();
    txCount = 0;
    return false;
}

bool CanTransport::receive(const PacketFilter& filter,
                           const PacketCallback& onPacket) {
    bool success = true;
    CanFrame frame;

    while (bus.read(frame)) {
        if (!receiveFrame(frame, filter, onPacket)) success = false;
    }

    return success;
}

bool CanTransport::receiveFrame(const CanFrame& frame,
                                const PacketFilter& filter,
                                const PacketCallback& onPacket) {
    if (frame.size == 0) return true;

    PartialPacket& partial = partialPackets[frame.id];
    const uint8_t* data = frame.data + 1;
    const size_t dataSize = frame.size - 1;
    bool success = true;

    if (frame.data[0] & CAN_FIRST_FRAME_FLAG) {
        success = partial.size == 0;
        partial.size = 0;

        if (dataSize < PTERYX_PACKET_HEADER_SIZE) return false;

        pteryx_packet_header_t header;
        memcpy(&header, data, PTERYX_PACKET_HEADER_SIZE);
        if (!filter(header)) return success;

        partial.size = PTERYX_PACKET_HEADER_SIZE + header.payloadSize +
                       PTERYX_PACKET_CRC_SIZE;
        partial.nextSequence = 0;
        partial.data.clear();
        partial.data.reserve(partial.size);
    } else if (partial.size == 0) {
        return true;
    }

    if ((frame.data[0] & CAN_SEQUENCE_MASK) != partial.nextSequence) {
        partial.size = 0;
        return false;
    }
    partial.nextSequence = (partial.nextSequence + 1) & CAN_SEQUENCE_MASK;

    const size_t missing = partial.size - partial.data.size();
    partial.data.insert(partial.data.end(), data,
                        data + std::min(dataSize, missing));

    if (partial.data.size() == partial.size) {
        partial.size = 0;
        onPacket(partial.data.data(), partial.data.size());
    }

    return success;
}
