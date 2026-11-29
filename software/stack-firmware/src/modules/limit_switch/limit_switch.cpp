#include "limit_switch.h"

#include "serial_logger/serial_logger.h"

void LimitSwitchModule::setup() {
    // TODO: call the ioExpander.initialize() function
    // TODO: setup pins for all 4 channels of the limit switch module

    // Example: configure pin 2 on the MCP23008 to be an INPUT
    ioExpander.pinMode(2, INPUT);
}

void LimitSwitchModule::runModule() {
    // TODO: read and print all 4 channels of the limit switch module

    // Example: read the state of pin 2 on the MCP23008, then print it
    bool limitSwitchState = ioExpander.digitalRead(2);
    SerialLogger::print("The limit switch state is: ");
    SerialLogger::printLine(std::to_string(limitSwitchState));
}

void LimitSwitchModule::loadConfiguration() {
    // TODO: read this module's settings out of the stack configuration
}

size_t LimitSwitchModule::generateSensorPacket(uint8_t* packetOut,
                                               size_t maxSize) {
    // TODO: pack the state of all 4 channels into packetOut and return how many
    // bytes were written
    return 0;
}

void LimitSwitchModule::receiveActuationPacket(const uint8_t* packet,
                                               size_t packetSize) {
    // A limit switch is an input only module, so there is nothing to actuate
}
