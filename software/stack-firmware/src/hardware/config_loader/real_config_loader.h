#pragma once

// ---------------------------------------------------------------------------
// ConfigLoader
//
// Stores a JSON configuration string, LZSS-compressed and CRC32-protected,
// in an external SPI NOR flash chip (Winbond W25Qxx or any JEDEC-compatible
// part: 0x06/0x05/0x03/0x02/0x20/0x9F command set).
//
// Target: Teensy 4.1 (Teensyduino). Uses the Arduino SPI library.
//
// Wiring note: the two QSPI footprints on the *bottom* of the Teensy 4.1 are
// on the FlexSPI2 bus and are NOT reachable through the SPI library. This
// class talks to a flash chip wired to a regular SPI port, e.g. SPI0:
//     SCK  -> pin 13      MOSI -> pin 11
//     MISO -> pin 12      CS   -> any free pin (passed to the constructor)
// ---------------------------------------------------------------------------

#include <Arduino.h>
#include <SPI.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class ConfigLoader {
   private:
    static constexpr uint32_t FLASH_SIZE = 1024UL * 1024UL;
    static constexpr uint32_t CONFIG_ADDR = 0;

    static constexpr uint32_t SECTOR_SIZE = 4096UL;  // 4 KiB erase granularity
    static constexpr uint32_t PAGE_SIZE = 256UL;     // program granularity
    static constexpr uint32_t MAX_CONFIG_SIZE = 32UL * 1024UL;

    static constexpr uint32_t MAGIC = 0x48414C45;  // "HALE"
    static constexpr uint16_t FORMAT_VERSION = 1;

    static constexpr uint32_t SPI_CLOCK_HZ = 30000000UL;

    static_assert(CONFIG_ADDR % SECTOR_SIZE == 0,
                  "CONFIG_ADDR must be sector aligned");

    struct ConfigHeader {
        uint32_t magic;
        uint16_t formatVersion;
        uint16_t reserved;

        uint32_t compressedSize;
        uint32_t uncompressedSize;

        uint32_t crc32;
    };

    static_assert(sizeof(ConfigHeader) == 20,
                  "ConfigHeader layout changed; bump FORMAT_VERSION");

    uint8_t _csPin;
    SPIClass& _spi;
    SPISettings _settings;

    bool _ready = false;
    uint32_t _jedecId = 0;
    uint32_t _capacity = 0;

    bool readHeader(ConfigHeader& header);
    bool validateHeader(const ConfigHeader& header);

    // --- low level flash access ------------------------------------------
    void select();
    void deselect();
    void sendAddress(uint32_t addr);

    uint8_t readStatus();
    bool waitUntilReady(uint32_t timeoutMs);
    bool writeEnable();

    bool flashRead(uint32_t addr, uint8_t* buf, size_t len);
    bool flashWrite(uint32_t addr, const uint8_t* buf, size_t len);
    bool eraseSector(uint32_t addr);

    // --- codec ------------------------------------------------------------
    static uint32_t crc32(const uint8_t* data, size_t length);
    static bool compress(const uint8_t* src, size_t len,
                         std::vector<uint8_t>& out);
    static bool decompress(const uint8_t* src, size_t srcLen, uint8_t* dst,
                           size_t dstLen);

   public:
    // csPin is driven as an output by begin(); spi defaults to SPI0.
    explicit ConfigLoader(uint8_t csPin, SPIClass& spi = SPI);

    // Initialises SPI, wakes the chip and verifies its JEDEC ID.
    // Must return true before any other call will do anything useful.
    bool begin();

    // Compress and store configuration. Verifies by reading back.
    bool writeConfig(const std::string& json);

    // Read, decompress, and validate configuration.
    // Returns empty string on failure.
    std::string readConfig();

    // Check whether a valid configuration exists.
    bool hasValidConfig();

    // Erase stored configuration.
    bool clearConfig();

    // Diagnostics, valid after a successful begin().
    uint32_t jedecId() const {
        return _jedecId;
    }
    uint32_t chipCapacity() const {
        return _capacity;
    }
    bool ready() const {
        return _ready;
    }

    // Largest JSON payload accepted by writeConfig().
    static constexpr uint32_t maxConfigSize() {
        return MAX_CONFIG_SIZE;
    }
};