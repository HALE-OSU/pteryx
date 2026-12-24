#pragma once

#include "module.h"
#include <vector>

class Baseboard : public Module {
    // Modules stacked on top of this baseboard
    std::vector<Module*> modules;

   public:
    Baseboard(uint8_t moduleId, ModuleType type, std::vector<Module*> modules);
    void setup() override;
    void run() override;
    size_t generateSensorPacket(uint8_t* packetOut, size_t maxSize) override;
    void receiveActuationPacket(const uint8_t* packet,
                                size_t packetSize) override;
};