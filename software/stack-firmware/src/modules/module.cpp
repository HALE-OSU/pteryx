#include "module.h"

#include "time/time.h"

Module::Module(uint8_t id, ModuleType type) : id(id), type(type) {}

bool Module::loop() {
    const uint32_t now = Time::getMillis();
    if (now - lastUpdateTime < updateIntervalMs) return false;

    lastUpdateTime = now;
    run();
    return true;
}
