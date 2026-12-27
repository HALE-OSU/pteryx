#include "time.h"

#include <Arduino.h>

std::string Time::getTimestampString() {
    // TODO: time not implemented
    return "TIME NOT IMPLEMENTED";
}

long long Time::getTimestampUnix() {
    // TODO: time not implemented
    return -1;
}

uint32_t Time::getMillis() {
    return millis();
}
