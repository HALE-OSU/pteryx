#ifdef ENV_TEENSY
#include <Arduino.h>
#endif

#include "baseboard/baseboard.h"
#include "networking/network_controller/network_controller.h"

#include <cstring>

#include "time/time.h"

Baseboard baseboard(0, ModuleType::BASEBOARD, {});
NetworkController networkController;

void setup() {
    baseboard.setup();
    printf("%s\n", Time::getTimestampString().c_str());
    networkController.setup();

    networkController.registerCommandPacketCallback(
        PTERYX_STACK_MODULE_ID, [](PteryxCommand command) {
            if (command == PteryxCommand::PING) {
                networkController.sendCommand(PTERYX_STACK_MODULE_ID,
                                              PteryxCommand::PONG);
            }
        });
}

void loop() {
    baseboard.loop();
    networkController.loop();

    // TODO: placeholder traffic until modules generate their own packets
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
