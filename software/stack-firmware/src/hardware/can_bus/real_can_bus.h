#pragma once

#include "can_frame.h"

class CanBus {
   public:
    void setup();

    /** Returns false if no frame is waiting */
    bool read(CanFrame& frameOut);

    /** Returns false if the previous frame is still being sent */
    bool write(const CanFrame& frame);

    /** Discards a frame that is still waiting to be sent */
    void cancelWrite();
};
