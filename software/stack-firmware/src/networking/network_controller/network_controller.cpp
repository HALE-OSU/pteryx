#include "network_controller.h"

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
    ws.loop();
#endif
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

void NetworkController::sendCommand(uint8_t moduleId, uint8_t commandCode) {
    SerialLogger::printLine("[Networking]: Sending Command");

    // Payload size is 1 because a commandCode is exactly 1 byte
    sendPacket(moduleId, PteryxPacketType::COMMAND, &commandCode, 1);
}
