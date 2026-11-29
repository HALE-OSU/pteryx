#include "packet_builder.h"

bool PacketBuilder::buildPteryxPacket(pteryx_packet_header_t header,
                                      const uint8_t* payload,
                                      const uint8_t*& packetOut,
                                      size_t& packetSizeOut) {
    if (header.payloadSize > 0 && payload == nullptr) return false;
    if (header.payloadSize > MAX_PACKET_PAYLOAD_SIZE) return false;

    uint8_t* ptr = buffer;

    // Copy the packet header to buffer and advance ptr
    memcpy(ptr, &header, PTERYX_PACKET_HEADER_SIZE);
    ptr += PTERYX_PACKET_HEADER_SIZE;

    // Copy the payload to the buffer
    if (header.payloadSize > 0) {
        memcpy(ptr, payload, header.payloadSize);
        ptr += header.payloadSize;
    }

    // Checksum everything written so far, so a receiver can verify the header
    // and the payload together, then append it little-endian like every other
    // multi-byte field
    const size_t checksummedSize =
        PTERYX_PACKET_HEADER_SIZE + header.payloadSize;
    const uint16_t crc = crc16CcittFalse(buffer, checksummedSize);
    *ptr++ = static_cast<uint8_t>(crc & 0xFF);
    *ptr++ = static_cast<uint8_t>(crc >> 8);

    // Return buffer as packetOut
    packetOut = buffer;
    packetSizeOut = checksummedSize + PTERYX_PACKET_CRC_SIZE;

    return true;
}
