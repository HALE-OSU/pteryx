#pragma once

#include <cstddef>
#include <cstdint>

#include "packet_builder/packet.h"
#include "packet_builder/packet_builder.h"

#ifdef ENV_TEENSY
// TODO: CAN communication
// TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
#include "network_protocols/websocket/websocket.h"
#endif

class NetworkController {
   private:
#ifdef ENV_TEENSY
    // TODO: CAN communication
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE

    Websocket ws;
#endif

    PacketBuilder packetBuilder;

    // Identifies this stack to the dashboard when several are on the bus.
    // TODO: read this from the stack configuration once config loading lands
    uint8_t stackId = 0;

    void sendPacket(uint8_t moduleId, PteryxPacketType packetType,
                    const uint8_t* payload, size_t payloadSize);

   public:
    /** Setup the network controller */
    void setup();

    /** Listen for incoming data */
    void loop();

    void sendSensorPacket(uint8_t moduleId, const uint8_t* payload,
                          size_t payloadSize);

    void sendActuatorPacket(uint8_t moduleId, const uint8_t* payload,
                            size_t payloadSize);

    /** @param moduleId - the ID of the module to target. Pass
     * PTERYX_STACK_MODULE_ID for commands meant for the Pteryx stack rather
     * than a specific module. */
    void sendCommand(uint8_t moduleId, uint8_t commandCode);

    /** Registers a function that will be called when an actuator data packer is
     * received for a specific module. */
    void registerActuatorPacketCallback(uint8_t moduleId);

    /** Registers a function that will be called when a command code is received
     * for a specific module.
     * @param moduleId - the ID of the module to target. Pass
     * PTERYX_STACK_MODULE_ID for commands meant for the Pteryx stack rather
     * than a specific module. */
    void registerCommandPacketCallback(uint8_t moduleId);
};
