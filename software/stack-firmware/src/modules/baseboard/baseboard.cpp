#include "baseboard.h"

#include <string>
#include <utility>

#include "filesystem/filesystem.h"
#include "serial_logger/serial_logger.h"
#include "utils/config_parser/config_parser.h"

constexpr size_t MAX_SENSOR_PAYLOAD_SIZE = 1024;

Baseboard::Baseboard(uint8_t id, ModuleType type, NetworkController& network)
    : Module(id, type), network(network) {}

void Baseboard::setup() {
    SerialLogger::printLine("[Baseboard]: Configuration Begin");
    SerialLogger::addIndent();

    Filesystem::initialize();

    network.registerCommandPacketCallback(
        PTERYX_STACK_MODULE_ID,
        [this](PteryxCommand command, const uint8_t* data, size_t dataSize) {
            receiveCommand(command, data, dataSize);
        });
    loadConfig();

    SerialLogger::removeIndent();
    SerialLogger::printLine("[Baseboard]: Configuration End");
}

void Baseboard::loadConfig() {
    StackConfig config;

    if (!configLoader.begin() ||
        !ConfigParser::parse(configLoader.readConfig(), config)) {
        SerialLogger::logError(
            "[Baseboard]: No valid configuration, running as stack 0 with no "
            "modules");
        return;
    }

    network.setStackId(config.stackId);
    for (std::unique_ptr<Module>& module : config.modules) {
        addModule(std::move(module));
    }
}

void Baseboard::addModule(std::unique_ptr<Module> module) {
    module->setup();
    network.registerActuatorPacketCallback(
        module->getId(),
        [target = module.get()](const uint8_t* payload, size_t payloadSize) {
            target->receiveActuationPacket(payload, payloadSize);
        });
    modules.push_back(std::move(module));
}

void Baseboard::run() {
    uint8_t payload[MAX_SENSOR_PAYLOAD_SIZE];

    for (std::unique_ptr<Module>& module : modules) {
        if (!module->loop()) continue;

        const size_t size =
            module->generateSensorPacket(payload, sizeof(payload));
        if (size > 0) network.sendSensorPacket(module->getId(), payload, size);
    }
}

void Baseboard::receiveCommand(PteryxCommand command, const uint8_t* data,
                               size_t dataSize) {
    const uint8_t commandCode = static_cast<uint8_t>(command);

    if (command == PteryxCommand::PING) {
        network.sendReply(PteryxCommand::PONG);
    } else if (command == PteryxCommand::SET_CONFIG) {
        // Takes effect the next time the stack starts
        const std::string json(reinterpret_cast<const char*>(data), dataSize);
        StackConfig config;
        const bool saved = ConfigParser::parse(json, config) &&
                           configLoader.writeConfig(json);
        network.sendReply(saved ? PteryxCommand::ACK : PteryxCommand::NACK,
                          &commandCode, 1);
    } else if (command == PteryxCommand::GET_CONFIG) {
        const std::string json = configLoader.readConfig();
        if (json.empty()) {
            network.sendReply(PteryxCommand::NACK, &commandCode, 1);
        } else {
            network.sendReply(PteryxCommand::CONFIG,
                              reinterpret_cast<const uint8_t*>(json.data()),
                              json.size());
        }
    } else {
        SerialLogger::logError("[Baseboard]: Unknown command " +
                               std::to_string(commandCode));
    }
}

size_t Baseboard::generateSensorPacket(uint8_t* packetOut, size_t maxSize) {
    return 0;
}

void Baseboard::receiveActuationPacket(const uint8_t* packet,
                                       size_t packetSize) {}
