#include <cstdint>
#include <cstdlib>
#include <string>

class Filesystem {
   public:
    static void initialize();

    const char* loadConfiguration();

    static void logError(std::string message);
    static void logCrash(std::string message);
};