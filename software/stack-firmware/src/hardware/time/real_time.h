#pragma once

#include <cstdint>
#include <string>

class Time {
   public:
    static std::string getTimestampString();
    static long long getTimestampUnix();

    /** Milliseconds since an arbitrary start. Use this to time intervals. */
    static uint32_t getMillis();
};