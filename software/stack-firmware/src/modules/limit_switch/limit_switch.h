#pragma once

#include "mcp23008/mcp23008.h"
#include "module.h"

class LimitSwitchModule : public Module {
   private:
    MCP23008 ioExpander;

   public:
    void setup() override;
    void runModule() override;
    void loadConfiguration() override;
    size_t generateSensorPacket(uint8_t* packetOut, size_t maxSize) override;
    void receiveActuationPacket(const uint8_t* packet,
                                size_t packetSize) override;
};
