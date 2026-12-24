#pragma once

#include <cstddef>
#include <cstdint>

/**
 * Computes the CRC-16/CCITT-FALSE checksum of a block of bytes.
 *
 * This is the checksum appended to every Pteryx packet. The parameters are the
 * standard ones for CRC-16/CCITT-FALSE (polynomial 0x1021, initial value
 * 0xFFFF, input and output not reflected, no final XOR), so any decoder can
 * reproduce it from an off-the-shelf implementation. The checksum of the ASCII
 * string "123456789" is 0x29B1, which is the usual way to confirm two
 * implementations agree — test_crc16 checks exactly that.
 *
 * The checksum is computed a bit at a time rather than from a lookup table.
 * That trades a little speed for 512 bytes of flash, which is the better deal
 * on a microcontroller that is only checksumming packets.
 *
 * @param data - the bytes to checksum. May be nullptr only if length is 0.
 * @param length - how many bytes to read from data
 * @param crc - the value to start from. Leave at the default to checksum a
 * whole block; pass the result of a previous call to continue across two
 * non-adjacent blocks.
 *
 * @returns the 16 bit checksum
 */
uint16_t crc16CcittFalse(const uint8_t* data, size_t length,
                         uint16_t crc = 0xFFFF);
