#include "network_controller.h"

#include "packet_builder/packet_parser.h"
#include "serial_logger/serial_logger.h"

void NetworkController::setup() {
#ifdef ENV_TEENSY
    // TODO: CAN communication
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
    ws.setup();
#endif
}

void NetworkController::loop() {
#ifdef ENV_TEENSY
    // TODO: CAN communication
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
    ws.loop([this](const uint8_t* packet, size_t packetSize) {
        receivePacket(packet, packetSize);
    });
#endif
}

void NetworkController::receivePacket(const uint8_t* packet,
                                      size_t packetSize) {
    pteryx_packet_header_t header;
    const uint8_t* payload;

    if (!parsePteryxPacket(packet, packetSize, header, payload)) {
        SerialLogger::logError("[Networking]: Received a malformed packet");
        return;
    }

    if (header.stackId != stackId) return;

    if (header.packetType == PteryxPacketType::ACTUATOR) {
        auto callback = actuatorCallbacks.find(header.moduleId);
        if (callback != actuatorCallbacks.end()) {
            callback->second(payload, header.payloadSize);
            return;
        }
    } else if (header.packetType == PteryxPacketType::COMMAND &&
               header.payloadSize == 1) {
        auto callback = commandCallbacks.find(header.moduleId);
        if (callback != commandCallbacks.end()) {
            callback->second(static_cast<PteryxCommand>(payload[0]));
            return;
        }
    }

    SerialLogger::logError("[Networking]: Unhandled packet for module " +
                           std::to_string(header.moduleId));
}

void NetworkController::sendPacket(uint8_t moduleId,
                                   PteryxPacketType packetType,
                                   const uint8_t* payload, size_t payloadSize) {
    if (payloadSize > MAX_PACKET_PAYLOAD_SIZE) {
        SerialLogger::logError(
            "[Networking]: Payload of " + std::to_string(payloadSize) +
            " bytes is too large to send; the limit is " +
            std::to_string(MAX_PACKET_PAYLOAD_SIZE));
        return;
    }

    pteryx_packet_header_t header;
    header.packetType = packetType;
    header.stackId = stackId;
    header.moduleId = moduleId;
    header.payloadSize = static_cast<uint16_t>(payloadSize);

    const uint8_t* packet;
    size_t packetSize;

    if (!packetBuilder.buildPteryxPacket(header, payload, packet, packetSize)) {
        SerialLogger::logError(
            "[Networking]: Failed to build packet for module " +
            std::to_string(moduleId));
        return;
    }

#ifdef ENV_TEENSY
    // TODO: CAN communication
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
    ws.send(packet, packetSize);
#endif
}

void NetworkController::sendSensorPacket(uint8_t moduleId,
                                         const uint8_t* payload,
                                         size_t payloadSize) {
    sendPacket(moduleId, PteryxPacketType::SENSOR, payload, payloadSize);
}

void NetworkController::sendActuatorPacket(uint8_t moduleId,
                                           const uint8_t* payload,
                                           size_t payloadSize) {
    sendPacket(moduleId, PteryxPacketType::ACTUATOR, payload, payloadSize);
}

void NetworkController::sendCommand(uint8_t moduleId, PteryxCommand command) {
    SerialLogger::printLine("[Networking]: Sending Command");

    const uint8_t payload = static_cast<uint8_t>(command);
    sendPacket(moduleId, PteryxPacketType::COMMAND, &payload, 1);
}

void NetworkController::registerActuatorPacketCallback(
    uint8_t moduleId, ActuatorPacketCallback callback) {
    actuatorCallbacks[moduleId] = callback;
}

void NetworkController::registerCommandPacketCallback(
    uint8_t moduleId, CommandPacketCallback callback) {
    commandCallbacks[moduleId] = callback;
}
