#pragma once

#include "mcp23008/mcp23008.h"
#include "module.h"

constexpr int LIMIT_SWITCH_CHANNELS = 4;

struct LimitSwitchChannel {
    bool inverted;
    int value;
};

class LimitSwitchModule : public Module {
   private:
    MCP23008 ioExpander;

    LimitSwitchChannel channels[LIMIT_SWITCH_CHANNELS];

   public:
    LimitSwitchModule(uint8_t moduleId, ModuleType type,
                      LimitSwitchChannel channels[LIMIT_SWITCH_CHANNELS]);
    void setup() override;
    void run() override;
    size_t generateSensorPacket(uint8_t* packetOut, size_t maxSize) override;
    void receiveActuationPacket(const uint8_t* packet,
                                size_t packetSize) override;
};
