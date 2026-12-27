#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <utility>

#include "network_protocols/can/can_transport.h"
#include "packet_builder/packet.h"
#include "packet_builder/packet_builder.h"

#ifdef ENV_TEENSY
// TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
#include "network_protocols/websocket/websocket.h"
#endif

using SensorPacketCallback =
    std::function<void(const uint8_t* payload, size_t payloadSize)>;
using ActuatorPacketCallback =
    std::function<void(const uint8_t* payload, size_t payloadSize)>;
using CommandPacketCallback = std::function<void(
    PteryxCommand command, const uint8_t* data, size_t dataSize)>;

class NetworkController {
   private:
#ifdef ENV_TEENSY
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE

    Websocket ws;
#endif

    CanTransport can;
    PacketBuilder packetBuilder;

    // Identifies this stack when several are on the bus
    uint8_t stackId = 0;

    // By stack ID, then module ID
    std::map<std::pair<uint8_t, uint8_t>, SensorPacketCallback> sensorCallbacks;
    std::map<uint8_t, ActuatorPacketCallback> actuatorCallbacks;
    std::map<uint8_t, CommandPacketCallback> commandCallbacks;

    /** Whether this stack has any use for a packet */
    bool accepts(const pteryx_packet_header_t& header) const;

    void sendPacket(PteryxPacketType packetType, uint8_t targetStackId,
                    uint8_t moduleId, const uint8_t* payload,
                    size_t payloadSize);

   public:
    /** Setup the network controller */
    void setup();

    void setStackId(uint8_t id) {
        stackId = id;
    }

    /** Send queued data and listen for incoming data */
    void loop();

    /** Validates an incoming packet and passes it to the callback registered
     * for its module. Packets that this stack has no use for are ignored. */
    void receivePacket(const uint8_t* packet, size_t packetSize);

    /** Broadcasts data from one of this stack's modules */
    void sendSensorPacket(uint8_t moduleId, const uint8_t* payload,
                          size_t payloadSize);

    /** Controls a module on another stack */
    void sendActuatorPacket(uint8_t targetStackId, uint8_t moduleId,
                            const uint8_t* payload, size_t payloadSize);

    /** Sends a command to another stack.
     * @param moduleId - the ID of the module to target. Pass
     * PTERYX_STACK_MODULE_ID for commands meant for the Pteryx stack rather
     * than a specific module. */
    void sendCommand(uint8_t targetStackId, uint8_t moduleId,
                     PteryxCommand command, const uint8_t* data = nullptr,
                     size_t dataSize = 0);

    /** Answers a command that was sent to this stack */
    void sendReply(PteryxCommand reply, const uint8_t* data = nullptr,
                   size_t dataSize = 0);

    /** Registers a function that will be called when another stack sends sensor
     * data from a specific module. */
    void registerSensorPacketCallback(uint8_t sourceStackId, uint8_t moduleId,
                                      SensorPacketCallback callback);

    /** Registers a function that will be called when an actuator data packet is
     * received for a specific module. */
    void registerActuatorPacketCallback(uint8_t moduleId,
                                        ActuatorPacketCallback callback);

    /** Registers a function that will be called when a command code is received
     * for a specific module.
     * @param moduleId - the ID of the module to target. Pass
     * PTERYX_STACK_MODULE_ID for commands meant for the Pteryx stack rather
     * than a specific module. */
    void registerCommandPacketCallback(uint8_t moduleId,
                                       CommandPacketCallback callback);
};
