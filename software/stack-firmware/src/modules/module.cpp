#include "module.h"

Module::Module(uint8_t id, ModuleType type) : id(id), type(type) {}

void Module::loop() {
    // FOR NOW: calls run() every time
    // FUTURE: we will allow different types of modules to have
    // different min update intervals

    run();
}
