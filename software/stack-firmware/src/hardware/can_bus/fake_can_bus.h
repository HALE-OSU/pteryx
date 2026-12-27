#pragma once

#include <deque>
#include <vector>

#include "can_frame.h"

/** Every CanBus in the program is connected to the same fake bus */
class CanBus {
    inline static std::vector<CanBus*> nodes;

    std::deque<CanFrame> received;

   public:
    // Set to false to act like a bus with nothing else connected
    inline static bool connected = true;

    CanBus();
    ~CanBus();

    void setup();
    bool read(CanFrame& frameOut);
    bool write(const CanFrame& frame);
    void cancelWrite();
};
