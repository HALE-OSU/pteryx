#pragma once

// ---------------------------------------------------------------------------
// ConfigLoader - simulation build.
//
// Same API as the Teensy version, but the configuration is just a plain
// JSON file on disk: simulation/data/config/configuration.json
// No compression, no CRC, no flash.
// ---------------------------------------------------------------------------

#include <cstdint>
#include <string>

class ConfigLoader {
   private:
    static constexpr const char* DEFAULT_PATH =
        "simulation/data/config/configuration.json";

    uint8_t _csPin;
    std::string _path;

   public:
    // csPin is accepted and ignored, so simulation and hardware builds can
    // share the same construction code.
    explicit ConfigLoader(uint8_t csPin = 0);

    // Creates the config directory if it does not exist yet.
    bool begin();

    // Write configuration (overwrites the file).
    bool writeConfig(const std::string& json);

    // Read configuration. Returns empty string if there is none.
    std::string readConfig();

    // Check whether a configuration file exists and is non-empty.
    bool hasValidConfig();

    // Delete the stored configuration.
    bool clearConfig();

    // Where the configuration lives, for logging and tests.
    const std::string& path() const {
        return _path;
    }
    void setPath(const std::string& path) {
        _path = path;
    }
};