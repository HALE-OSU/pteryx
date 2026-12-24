#include "baseboard.h"
#include "serial_logger/serial_logger.h"

// #include <ArduinoJson.h>

#include <iostream>
#include <fstream>
#include <string>
#include "filesystem/filesystem.h"

#include <iostream>

Baseboard::Baseboard(uint8_t id, ModuleType type, std::vector<Module*> modules)
    : Module(id, type), modules(modules) {}

void Baseboard::setup() {
    SerialLogger::printLine("[Baseboard]: Configuration Begin");
    SerialLogger::addIndent();

    Filesystem::initialize();
    // TODO: config loading and error handling
    // auto config = Filesystem::loadConfiguration();

    // ConfigLoader configLoader;
    // configLoader.begin();
    // configLoader.writeConfig("HELLO, WORLD");
    // std::string config = configLoader.readConfig();

    // std::cout << "CONFIG: " << config << std::endl;

    // std::ifstream file("test.txt");

    // if (!file.is_open()) {
    //     std::cerr << "Failed to open file\n";
    //     return;
    // }

    // std::string content((std::istreambuf_iterator<char>(file)),
    //                     std::istreambuf_iterator<char>());

    // JsonDocument doc;
    // // const char* json =
    // //
    // "{\"sensor\":\"gps\",\"time\":1351824120,\"data\":[48.756080,2.302038]"
    // //     "}";

    // // Deserialize the JSON document
    // /DeserializationError error = deserializeJson(doc, content.c_str());

    // // Test if parsing succeeds
    // if (error) {
    //     SerialLogger::print("deserializeJson() failed: ");
    //     SerialLogger::print(error.c_str());
    //     return;
    // }

    // // Fetch the values
    // //
    // // Most of the time, you can rely on the implicit casts.
    // // In other case, you can do doc["time"].as<long>();
    // const char* sensor = doc["sensor"];
    // long time = doc["time"];
    // double latitude = doc["data"][0];
    // double longitude = doc["data"][1];

    // // Print the values
    // SerialLogger::printLine(sensor);
    // SerialLogger::printLine(std::to_string(time));
    // SerialLogger::printLine(std::to_string(latitude));
    // SerialLogger::printLine(std::to_string(longitude));

    SerialLogger::printLine("[Example Module 1]: Configuring");
    SerialLogger::printLine("[Example Module 2]: Configuring");

    SerialLogger::removeIndent();
    SerialLogger::printLine("[Baseboard]: Configuration End");
}

void Baseboard::run() {
    SerialLogger::printLine("[Baseboard]: Loop Begin");
    SerialLogger::addIndent();

    SerialLogger::printLine("[Example Module 1]: Updating");
    SerialLogger::printLine("[Example Module 2]: Updating");

    SerialLogger::removeIndent();
    SerialLogger::printLine("[Baseboard]: Loop End");
}

size_t Baseboard::generateSensorPacket(uint8_t* packetOut, size_t maxSize) {
    return 0;
}

void Baseboard::receiveActuationPacket(const uint8_t* packet,
                                       size_t packetSize) {}
