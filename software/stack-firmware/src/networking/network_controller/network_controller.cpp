#include "network_controller.h"

#include <vector>

#include "packet_builder/packet_parser.h"
#include "serial_logger/serial_logger.h"

void NetworkController::setup() {
    can.setup();

#ifdef ENV_TEENSY
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
    ws.setup();
#endif
}

void NetworkController::loop() {
    if (!can.transmit()) {
        SerialLogger::logError(
            "[Networking]: CAN bus is not responding, dropped unsent packets");
    }

    const bool received = can.receive(
        [this](const pteryx_packet_header_t& header) {
            return accepts(header);
        },
        [this](const uint8_t* packet, size_t packetSize) {
            receivePacket(packet, packetSize);
        });
    if (!received) {
        SerialLogger::logError("[Networking]: Lost part of a CAN packet");
    }

#ifdef ENV_TEENSY
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
    ws.loop([this](const uint8_t* packet, size_t packetSize) {
        receivePacket(packet, packetSize);
    });
#endif
}

bool NetworkController::accepts(const pteryx_packet_header_t& header) const {
    if (header.packetType == PteryxPacketType::SENSOR) {
        return sensorCallbacks.count({header.stackId, header.moduleId}) > 0;
    }
    return header.stackId == stackId;
}

void NetworkController::receivePacket(const uint8_t* packet,
                                      size_t packetSize) {
    pteryx_packet_header_t header;
    const uint8_t* payload;

    if (!parsePteryxPacket(packet, packetSize, header, payload)) {
        SerialLogger::logError("[Networking]: Received a malformed packet");
        return;
    }

    if (!accepts(header)) return;

    if (header.packetType == PteryxPacketType::SENSOR) {
        sensorCallbacks[{header.stackId, header.moduleId}](payload,
                                                           header.payloadSize);
        return;
    } else if (header.packetType == PteryxPacketType::ACTUATOR) {
        auto callback = actuatorCallbacks.find(header.moduleId);
        if (callback != actuatorCallbacks.end()) {
            callback->second(payload, header.payloadSize);
            return;
        }
    } else if (header.packetType == PteryxPacketType::COMMAND &&
               header.payloadSize >= 1) {
        auto callback = commandCallbacks.find(header.moduleId);
        if (callback != commandCallbacks.end()) {
            callback->second(static_cast<PteryxCommand>(payload[0]),
                             payload + 1, header.payloadSize - 1);
            return;
        }
    }

    SerialLogger::logError("[Networking]: Unhandled packet for module " +
                           std::to_string(header.moduleId));
}

void NetworkController::sendPacket(PteryxPacketType packetType,
                                   uint8_t targetStackId, uint8_t moduleId,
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
    header.stackId = targetStackId;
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

    if (!can.send(stackId, packet, packetSize)) {
        SerialLogger::logError("[Networking]: CAN queue is full");
    }

#ifdef ENV_TEENSY
    // TODO: Web dashboard communication over USB
#endif

#ifdef ENV_SIMULATE
    ws.send(packet, packetSize);
#endif
}

void NetworkController::sendSensorPacket(uint8_t moduleId,
                                         const uint8_t* payload,
                                         size_t payloadSize) {
    sendPacket(PteryxPacketType::SENSOR, stackId, moduleId, payload,
               payloadSize);
}

void NetworkController::sendActuatorPacket(uint8_t targetStackId,
                                           uint8_t moduleId,
                                           const uint8_t* payload,
                                           size_t payloadSize) {
    sendPacket(PteryxPacketType::ACTUATOR, targetStackId, moduleId, payload,
               payloadSize);
}

void NetworkController::sendCommand(uint8_t targetStackId, uint8_t moduleId,
                                    PteryxCommand command, const uint8_t* data,
                                    size_t dataSize) {
    SerialLogger::printLine("[Networking]: Sending Command");

    std::vector<uint8_t> payload = {static_cast<uint8_t>(command)};
    payload.insert(payload.end(), data, data + dataSize);
    sendPacket(PteryxPacketType::COMMAND, targetStackId, moduleId,
               payload.data(), payload.size());
}

void NetworkController::sendReply(PteryxCommand reply, const uint8_t* data,
                                  size_t dataSize) {
    sendCommand(stackId, PTERYX_STACK_MODULE_ID, reply, data, dataSize);
}

void NetworkController::registerSensorPacketCallback(
    uint8_t sourceStackId, uint8_t moduleId, SensorPacketCallback callback) {
    sensorCallbacks[{sourceStackId, moduleId}] = callback;
}

void NetworkController::registerActuatorPacketCallback(
    uint8_t moduleId, ActuatorPacketCallback callback) {
    actuatorCallbacks[moduleId] = callback;
}

void NetworkController::registerCommandPacketCallback(
    uint8_t moduleId, CommandPacketCallback callback) {
    commandCallbacks[moduleId] = callback;
}
