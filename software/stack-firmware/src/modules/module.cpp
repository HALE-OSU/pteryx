#include "module.h"

void Module::loop() {
    // FOR NOW: calls runModule() every time
    // FUTURE: we will allow different types of modules to have
    // different min update intervals

    runModule();
}
