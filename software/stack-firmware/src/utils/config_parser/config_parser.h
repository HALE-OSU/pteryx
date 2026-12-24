#pragma once

#include <string>
#include "serial_logger/serial_logger.h"
#include <defs.h>
#include "module.h"
#include "baseboard.h"
#include "limit_switch.h"

namespace ConfigParser {

Module* parseModule(std::string* json) {
    // TODO:
    ModuleType moduleType = ModuleType::LIMIT_SWITCH;
    unsigned int moduleId = 0;

    Module* result;

    switch (moduleType) {
        case ModuleType::BASEBOARD:
            result = parseBaseboardJson(json);
            break;
    }

    result.moduleType = moduleType;
    result.moduleId = moduleId;

    return result;
}

Baseboard* parseBaseboardJson(std::string* json) {
    SerialLogger::printLine("[Config_Parser]: Parsing baseboard module");
}

LimitSwitchModule* parseLimitSwitchJson(std::string* json, uint8_t id) {
    SerialLogger::printLine("[Config_Parser]: Parsing limit switch module");

    LimitSwitchChannel channels[LIMIT_SWITCH_CHANNELS] = {0};

    for (int i = 0; i < LIMIT_SWITCH_CHANNELS; i++) {
        SerialLogger::printLine(
            "[Config_Parser]: Parsing limit switch channel");
        channels[i].inverted = false;
    }

    return new LimitSwitchModule(1, ModuleType::LIMIT_SWITCH, channels);
}

void parsePressureTransducerJson(std::string* json) {
    SerialLogger::logError("[Config_Parser]: Limit switch result is null");
}
}  // namespace ConfigParser