#pragma once

#include <cstddef>
#include <cstdint>

#include "packet.h"

/** Returns false if the packet is malformed or its CRC does not match.
 * payloadOut points into packet. */
bool parsePteryxPacket(const uint8_t* packet, size_t packetSize,
                       pteryx_packet_header_t& headerOut,
                       const uint8_t*& payloadOut);
