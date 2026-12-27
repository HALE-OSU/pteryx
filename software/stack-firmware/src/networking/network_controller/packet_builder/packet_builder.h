#pragma once

#include <cstdint>
#include <cstring>

#include "crc16.h"
#include "packet.h"

class PacketBuilder {
   private:
    // This is a large buffer (65KB), so it's VERY important that it's allocated
    // once here rather than dynamically inside the buildPteryxPacket function,
    // which would lead to memory fragmentation
    uint8_t buffer[MAX_PTERYX_PACKET_SIZE];

   public:
    /**
     * Assembles a complete Pteryx packet: header, payload, then CRC.
     *
     * The caller fills in header.payloadSize; it is the length of the payload
     * buffer, and the CRC is appended past it, so packetSizeOut is always
     * larger than header.payloadSize.
     *
     * @param header - the packet header. payloadSize must match the number of
     * bytes available at payload.
     * @param payload - header.payloadSize bytes to copy in after the header.
     * May be nullptr only when header.payloadSize is 0.
     * @param packetOut - set, on success, to the finished packet. It points
     * into this object's internal buffer, so it is only valid until the next
     * call to buildPteryxPacket.
     * @param packetSizeOut - set, on success, to the total byte length of the
     * finished packet, CRC included.
     *
     * @returns true on success. Returns false, leaving packetOut and
     * packetSizeOut untouched, if payload is null for a non-empty payload or if
     * header.payloadSize exceeds MAX_PACKET_PAYLOAD_SIZE. Failures are not
     * logged here — the caller knows what it was trying to send, so it is in a
     * better position to say something useful about it.
     */
    bool buildPteryxPacket(pteryx_packet_header_t header,
                           const uint8_t* payload, const uint8_t*& packetOut,
                           size_t& packetSizeOut);
};
