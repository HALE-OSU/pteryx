#include "fake_config_loader.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

ConfigLoader::ConfigLoader(uint8_t csPin) : _csPin(csPin), _path(DEFAULT_PATH) {
    (void)_csPin;
}

bool ConfigLoader::begin() {
    std::error_code ec;

    const fs::path dir = fs::path(_path).parent_path();

    if (!dir.empty()) {
        fs::create_directories(dir, ec);
        if (ec) return false;
    }

    return true;
}

bool ConfigLoader::writeConfig(const std::string& json) {
    if (json.empty()) return false;

    if (!begin()) return false;  // make sure the directory exists

    // Write to a temporary file, then rename, so an interrupted write cannot
    // leave a half written configuration behind.
    const std::string tmp = _path + ".tmp";

    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;

        out.write(json.data(), static_cast<std::streamsize>(json.size()));
        if (!out) return false;
    }

    std::error_code ec;
    fs::rename(tmp, _path, ec);

    if (ec) {
        fs::remove(tmp, ec);
        return false;
    }

    return true;
}

std::string ConfigLoader::readConfig() {
    std::ifstream in(_path, std::ios::binary);
    if (!in) return {};

    std::ostringstream buffer;
    buffer << in.rdbuf();

    return buffer.str();
}

bool ConfigLoader::hasValidConfig() {
    std::error_code ec;

    if (!fs::is_regular_file(_path, ec)) return false;

    return fs::file_size(_path, ec) > 0 && !ec;
}

bool ConfigLoader::clearConfig() {
    std::error_code ec;

    fs::remove(_path, ec);

    return !ec;
}