#ifdef ENV_TEENSY
#include <Arduino.h>
#endif

#include "pteryx_stack.h"
#include "networking/network_controller/network_controller.h"

#include <cstring>

#include "time/time.h"

PteryxStack stack;
NetworkController networkController;

void setup() {
    stack.load_configuration();
    printf("%s\n", Time::getTimestampString().c_str());
    networkController.setup();
}

void loop() {
    stack.loop();
    networkController.loop();

    // TODO: placeholder traffic until modules generate their own packets
    networkController.sendCommand(PTERYX_STACK_MODULE_ID, 1);

    const char* message = "HELLO, WORLD!";
    networkController.sendSensorPacket(
        1, reinterpret_cast<const uint8_t*>(message), strlen(message));
}

#ifdef ENV_SIMULATE

// Libraries for adding a delay between loops
#include <thread>
#include <chrono>

/** The simulation environment has to manually call setup and loop in main()
 */
int main() {
    setup();

    while (1) {
        loop();

        // Delay between loop runs
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

#endif
