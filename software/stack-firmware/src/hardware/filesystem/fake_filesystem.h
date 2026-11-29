#include <cstdint>
#include <cstdlib>
#include <string>
#include <fstream>
#include <filesystem>

class Filesystem {
    static std::ofstream dataLog;
    static std::ofstream errorLog;

    static std::string logDir;

   public:
    static void initialize();

    static void logError(std::string message);
    static void logCrash(std::string message);
};