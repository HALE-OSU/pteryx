#ifdef ENV_TEENSY
#include <Arduino.h>
#endif

#include "baseboard/baseboard.h"
#include "networking/network_controller/network_controller.h"

#include "time/time.h"

NetworkController networkController;
Baseboard baseboard(0, ModuleType::BASEBOARD, networkController);

void setup() {
    baseboard.setup();
    printf("%s\n", Time::getTimestampString().c_str());
    networkController.setup();
}

void loop() {
    baseboard.loop();
    networkController.loop();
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
