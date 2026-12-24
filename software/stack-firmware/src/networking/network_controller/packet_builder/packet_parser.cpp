#include "packet_parser.h"

#include <cstring>

#include "crc16.h"

bool parsePteryxPacket(const uint8_t* packet, size_t packetSize,
                       pteryx_packet_header_t& headerOut,
                       const uint8_t*& payloadOut) {
    if (packetSize < PTERYX_PACKET_HEADER_SIZE + PTERYX_PACKET_CRC_SIZE) {
        return false;
    }

    pteryx_packet_header_t header;
    memcpy(&header, packet, PTERYX_PACKET_HEADER_SIZE);

    const size_t crcOffset = PTERYX_PACKET_HEADER_SIZE + header.payloadSize;
    if (packetSize != crcOffset + PTERYX_PACKET_CRC_SIZE) return false;

    const uint16_t crc = packet[crcOffset] | (packet[crcOffset + 1] << 8);
    if (crc != crc16CcittFalse(packet, crcOffset)) return false;

    headerOut = header;
    payloadOut = packet + PTERYX_PACKET_HEADER_SIZE;
    return true;
}
