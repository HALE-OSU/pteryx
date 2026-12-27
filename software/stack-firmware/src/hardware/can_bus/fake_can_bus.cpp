#include "fake_can_bus.h"

#include <algorithm>
#include <cstring>

CanBus::CanBus() {
    nodes.push_back(this);
}

CanBus::~CanBus() {
    nodes.erase(std::find(nodes.begin(), nodes.end(), this));
}

void CanBus::setup() {}

bool CanBus::read(CanFrame& frameOut) {
    if (received.empty()) return false;

    frameOut = received.front();
    received.pop_front();
    return true;
}

bool CanBus::write(const CanFrame& frame) {
    if (!connected) return false;

    // CAN FD only has these frame sizes, so the hardware pads with zeros
    CanFrame padded = {frame.id, 0, {0}};
    memcpy(padded.data, frame.data, frame.size);
    for (uint8_t size : {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64}) {
        padded.size = size;
        if (size >= frame.size) break;
    }

    for (CanBus* node : nodes) {
        if (node != this) node->received.push_back(padded);
    }
    return true;
}

void CanBus::cancelWrite() {}
