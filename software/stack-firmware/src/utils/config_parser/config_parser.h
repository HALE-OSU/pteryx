#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "module.h"

struct StackConfig {
    uint8_t stackId = 0;
    std::vector<std::unique_ptr<Module>> modules;
};

namespace ConfigParser {

/** Returns false if any part of the configuration is invalid */
bool parse(const std::string& json, StackConfig& configOut);

}  // namespace ConfigParser
