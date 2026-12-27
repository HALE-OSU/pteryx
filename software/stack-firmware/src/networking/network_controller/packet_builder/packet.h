#pragma once

#include <cstddef>
#include <cstdint>

// Pteryx packets are little-endian. If the target is big-endian, throw a
// compiler error
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "Pteryx packets are little-endian, but this target is big-endian"
#endif

/** What a Pteryx packet carries.
 *
 * These values travel over the wire, so the dashboard decodes them by number.
 * Never renumber an existing entry — only append new ones. */
enum class PteryxPacketType : uint8_t {
    SENSOR = 0,
    ACTUATOR = 1,
    COMMAND = 2,
};

/** First payload byte of a COMMAND packet, followed by any data that the
 * command needs. Never renumber, only append. */
enum class PteryxCommand : uint8_t {
    PING = 0,
    PONG = 1,        // Reply to PING
    SET_CONFIG = 2,  // Data: configuration JSON
    GET_CONFIG = 3,
    CONFIG = 4,  // Reply to GET_CONFIG. Data: configuration JSON
    ACK = 5,     // Data: the command that succeeded
    NACK = 6,    // Data: the command that failed
};

/** moduleId value meaning "this packet is for the stack itself, not for any one
 * module". Modules are numbered from 0, so the top of the range is free. */
constexpr uint8_t PTERYX_STACK_MODULE_ID = 0xFF;

/** Sender ID of the control computer on the CAN bus. Not a valid stackId. */
constexpr uint8_t PTERYX_CONTROL_COMPUTER_ID = 0xFF;

// The beginning of ANY Pteryx packet
// Packet format:
// | Pteryx Packet Header | Variable Length Payload | CRC |
// Note that the variable length payload in this context INCLUDES the header for
// that type of packet
//
// The struct is packed because it is copied straight into a packet so any
// padding added by the compiler would mess up the alignment
#pragma pack(push, 1)
struct pteryx_packet_header_t {
    PteryxPacketType packetType;
    uint8_t stackId;
    uint8_t moduleId;
    uint16_t payloadSize;  // Byte size of all other data, including the header
                           // for whatever type of packet this is (e.x. sensor
                           // packet header). Does NOT include the CRC.
};
#pragma pack(pop)

constexpr size_t PTERYX_PACKET_HEADER_SIZE = sizeof(pteryx_packet_header_t);

// Pteryx packet cyclic redundancy check
constexpr size_t PTERYX_PACKET_CRC_SIZE = 2;

// 65535 bytes (~64 kB), which is roughly 6% of a Teensy 4.1's RAM.
constexpr size_t MAX_PTERYX_PACKET_SIZE = 65535;

constexpr size_t MAX_PACKET_PAYLOAD_SIZE =
    MAX_PTERYX_PACKET_SIZE - PTERYX_PACKET_HEADER_SIZE - PTERYX_PACKET_CRC_SIZE;

// payloadSize has to be able to describe any payload the builder will accept,
// otherwise an oversized payload would wrap around to a small value.
static_assert(MAX_PACKET_PAYLOAD_SIZE <= UINT16_MAX,
              "payloadSize is too narrow to hold a maximum-size payload");
