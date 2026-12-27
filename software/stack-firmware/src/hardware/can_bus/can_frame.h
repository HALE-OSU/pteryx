#pragma once

#include <cstddef>
#include <cstdint>

constexpr size_t CAN_FRAME_SIZE = 64;

struct CanFrame {
    uint16_t id;
    uint8_t size;
    uint8_t data[CAN_FRAME_SIZE];
};
