#include "crc16.h"

uint16_t crc16CcittFalse(const uint8_t* data, size_t length, uint16_t crc) {
    for (size_t i = 0; i < length; i++) {
        // Bring the next byte into the top of the register
        crc ^= static_cast<uint16_t>(data[i]) << 8;

        for (int bit = 0; bit < 8; bit++) {
            // Shift the top bit out, and fold the polynomial back in whenever
            // the bit that was shifted out was a 1
            if (crc & 0x8000) {
                crc = static_cast<uint16_t>((crc << 1) ^ 0x1021);
            } else {
                crc = static_cast<uint16_t>(crc << 1);
            }
        }
    }

    return crc;
}
