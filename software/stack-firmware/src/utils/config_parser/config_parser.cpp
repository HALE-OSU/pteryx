#include "config_parser.h"

#include <ArduinoJson.h>

#include <set>

#include "limit_switch/limit_switch.h"
#include "network_controller/packet_builder/packet.h"

constexpr uint16_t DEFAULT_UPDATE_RATE_HZ = 10;
constexpr uint16_t MAX_UPDATE_RATE_HZ = 1000;

static std::unique_ptr<Module> parseLimitSwitch(uint8_t id, JsonObject json) {
    LimitSwitchChannel channels[LIMIT_SWITCH_CHANNELS] = {};
    for (int i = 0; i < LIMIT_SWITCH_CHANNELS; i++) {
        channels[i].inverted = json["channels"][i]["inverted"] | false;
    }

    return std::unique_ptr<Module>(
        new LimitSwitchModule(id, ModuleType::LIMIT_SWITCH, channels));
}

static std::unique_ptr<Module> parseModule(JsonObject json) {
    if (!json["id"].is<uint8_t>()) return nullptr;
    const uint8_t id = json["id"];

    std::unique_ptr<Module> module;
    if (json["type"] == "LIMIT_SWITCH") module = parseLimitSwitch(id, json);
    if (!module) return nullptr;

    uint16_t updateRate = DEFAULT_UPDATE_RATE_HZ;
    if (!json["update_rate_hz"].isNull()) updateRate = json["update_rate_hz"];
    if (updateRate < 1 || updateRate > MAX_UPDATE_RATE_HZ) return nullptr;
    module->setUpdateInterval(1000 / updateRate);

    return module;
}

bool ConfigParser::parse(const std::string& json, StackConfig& configOut) {
    JsonDocument document;
    if (deserializeJson(document, json)) return false;
    if (!document["stack_id"].is<uint8_t>()) return false;
    if (!document["modules"].is<JsonArray>()) return false;

    StackConfig config;
    config.stackId = document["stack_id"];
    if (config.stackId == PTERYX_CONTROL_COMPUTER_ID) return false;

    // 0 is the baseboard
    std::set<uint8_t> usedIds = {0, PTERYX_STACK_MODULE_ID};

    for (JsonObject moduleJson : document["modules"].as<JsonArray>()) {
        std::unique_ptr<Module> module = parseModule(moduleJson);
        if (!module || !usedIds.insert(module->getId()).second) return false;
        config.modules.push_back(std::move(module));
    }

    configOut = std::move(config);
    return true;
}
