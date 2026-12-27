#pragma once

#include <cstddef>
#include <cstdint>
#include "defs.h"

class Module {
   private:
    uint8_t id;
    ModuleType type;
    uint32_t updateIntervalMs = 0;
    uint32_t lastUpdateTime = 0;

   public:
    Module(uint8_t id, ModuleType type);
    virtual ~Module() = default;

    uint8_t getId() const {
        return id;
    }

    void setUpdateInterval(uint32_t intervalMs) {
        updateIntervalMs = intervalMs;
    }

    /** Calls run() if the update interval has passed.
     * @returns true if run() was called */
    bool loop();

    /** Sets up any hardware devices used by this module */
    virtual void setup() = 0;

    /** Updates this module */
    virtual void run() = 0;

    /** Writes this module's latest readings into packetOut as the payload of a
     * sensor packet.
     *
     * @param packetOut - the buffer to write into
     * @param maxSize - how many bytes are available at packetOut. Writing more
     * than this overruns the caller's buffer, so a module that needs more room
     * must write nothing and return 0.
     *
     * @returns the number of bytes written, or 0 if there is nothing to send */
    virtual size_t generateSensorPacket(uint8_t* packetOut, size_t maxSize) = 0;

    virtual void receiveActuationPacket(const uint8_t* packet,
                                        size_t packetSize) = 0;
};
