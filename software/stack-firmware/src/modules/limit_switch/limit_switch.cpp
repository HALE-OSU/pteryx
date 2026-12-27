#include "limit_switch.h"

#include <algorithm>

LimitSwitchModule::LimitSwitchModule(
    uint8_t id, ModuleType type,
    LimitSwitchChannel channels[LIMIT_SWITCH_CHANNELS])
    : Module(id, type) {
    std::copy(channels, channels + LIMIT_SWITCH_CHANNELS, this->channels);
}

void LimitSwitchModule::setup() {
    // TODO: call the ioExpander.initialize() function
    for (int i = 0; i < LIMIT_SWITCH_CHANNELS; i++) {
        ioExpander.pinMode(i, INPUT);
    }
}

void LimitSwitchModule::run() {
    for (int i = 0; i < LIMIT_SWITCH_CHANNELS; i++) {
        channels[i].value = ioExpander.digitalRead(i) != channels[i].inverted;
    }
}

size_t LimitSwitchModule::generateSensorPacket(uint8_t* packetOut,
                                               size_t maxSize) {
    if (maxSize < 1) return 0;

    // One bit per channel
    packetOut[0] = 0;
    for (int i = 0; i < LIMIT_SWITCH_CHANNELS; i++) {
        packetOut[0] |= channels[i].value << i;
    }
    return 1;
}

void LimitSwitchModule::receiveActuationPacket(const uint8_t* packet,
                                               size_t packetSize) {
    // A limit switch is an input only module, so there is nothing to actuate
}
