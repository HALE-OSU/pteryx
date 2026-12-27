#pragma once

#include <memory>
#include <vector>

#include "config_loader/config_loader.h"
#include "module.h"
#include "network_controller/network_controller.h"

// TODO: confirm once the baseboard is designed
constexpr uint8_t CONFIG_FLASH_CS_PIN = 10;

class Baseboard : public Module {
   private:
    NetworkController& network;
    ConfigLoader configLoader{CONFIG_FLASH_CS_PIN};

    // Modules stacked on top of this baseboard
    std::vector<std::unique_ptr<Module>> modules;

    void loadConfig();
    void receiveCommand(PteryxCommand command, const uint8_t* data,
                        size_t dataSize);

   public:
    Baseboard(uint8_t moduleId, ModuleType type, NetworkController& network);

    /** Sets up a module and connects it to the network */
    void addModule(std::unique_ptr<Module> module);

    /** Loads the configuration and sets up every module in it */
    void setup() override;

    /** Updates every module and sends its sensor data */
    void run() override;

    size_t generateSensorPacket(uint8_t* packetOut, size_t maxSize) override;
    void receiveActuationPacket(const uint8_t* packet,
                                size_t packetSize) override;
};
