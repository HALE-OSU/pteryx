#include "real_config_loader.h"

#include <algorithm>
#include <cstring>

// SPI NOR flash command set (Winbond W25Qxx)
namespace {

constexpr uint8_t CMD_WRITE_ENABLE = 0x06;
constexpr uint8_t CMD_READ_STATUS1 = 0x05;
constexpr uint8_t CMD_READ_DATA = 0x03;
constexpr uint8_t CMD_PAGE_PROGRAM = 0x02;
constexpr uint8_t CMD_SECTOR_ERASE_4K = 0x20;
constexpr uint8_t CMD_JEDEC_ID = 0x9F;
constexpr uint8_t CMD_RELEASE_POWER_DOWN = 0xAB;

constexpr uint8_t STATUS_BUSY = 0x01;
constexpr uint8_t STATUS_WEL = 0x02;

constexpr uint32_t PROGRAM_TIMEOUT_MS = 100;
constexpr uint32_t ERASE_TIMEOUT_MS = 3000;

}  // namespace

namespace {

constexpr size_t LZ_WINDOW = 4096;
constexpr size_t LZ_WINDOW_MASK = LZ_WINDOW - 1;
constexpr size_t LZ_MIN_MATCH = 3;
constexpr size_t LZ_MAX_MATCH = 18;

constexpr size_t LZ_HASH_BITS = 12;
constexpr size_t LZ_HASH_SIZE = 1u << LZ_HASH_BITS;
constexpr size_t LZ_MAX_CHAIN = 64;  // match-search effort

constexpr uint16_t LZ_NIL = 0xFFFF;

inline uint16_t lzHash3(const uint8_t* p) {
    return static_cast<uint16_t>(((static_cast<uint32_t>(p[0]) << 10) ^
                                  (static_cast<uint32_t>(p[1]) << 5) ^
                                  static_cast<uint32_t>(p[2])) &
                                 (LZ_HASH_SIZE - 1));
}

}  // namespace

uint32_t ConfigLoader::crc32(const uint8_t* data, size_t length) {
    // Standard CRC-32 (IEEE 802.3), reflected, poly 0xEDB88320.
    uint32_t crc = 0xFFFFFFFFu;

    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];

        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }

    return ~crc;
}

bool ConfigLoader::compress(const uint8_t* src, size_t len,
                            std::vector<uint8_t>& out) {
    out.clear();

    if (src == nullptr || len == 0) return false;

    // Positions are stored as uint16_t, and 0xFFFF is the "empty" sentinel.
    if (len > 0xFFFEu) return false;

    // Worst case is one flag bit per literal: len + len/8 + 1 bytes.
    out.reserve(len + (len / 8) + 2);

    std::vector<uint16_t> head(LZ_HASH_SIZE, LZ_NIL);
    std::vector<uint16_t> prev(LZ_WINDOW, LZ_NIL);

    auto insert = [&](size_t pos) {
        if (pos + LZ_MIN_MATCH > len) return;
        const uint16_t h = lzHash3(src + pos);
        prev[pos & LZ_WINDOW_MASK] = head[h];
        head[h] = static_cast<uint16_t>(pos);
    };

    size_t pos = 0;
    size_t flagPos = 0;
    uint8_t flagBit = 0;

    while (pos < len) {
        if (flagBit == 0) {
            flagPos = out.size();
            out.push_back(0);
            flagBit = 1;
        }

        size_t bestLen = 0;
        size_t bestDist = 0;

        if (pos + LZ_MIN_MATCH <= len) {
            const size_t maxLen = std::min(LZ_MAX_MATCH, len - pos);

            uint16_t cand = head[lzHash3(src + pos)];
            size_t chain = 0;

            while (cand != LZ_NIL && chain++ < LZ_MAX_CHAIN) {
                const size_t candPos = cand;

                if (candPos >= pos) break;  // stale entry

                const size_t dist = pos - candPos;
                if (dist > LZ_WINDOW) break;

                size_t l = 0;
                while (l < maxLen && src[candPos + l] == src[pos + l]) ++l;

                if (l > bestLen) {
                    bestLen = l;
                    bestDist = dist;
                    if (l == maxLen) break;  // cannot do better
                }

                const uint16_t next = prev[candPos & LZ_WINDOW_MASK];
                if (next == LZ_NIL || next >= candPos) break;  // keep it finite
                cand = next;
            }
        }

        if (bestLen >= LZ_MIN_MATCH) {
            const uint16_t encoded = static_cast<uint16_t>(bestDist - 1);

            out.push_back(static_cast<uint8_t>(encoded & 0xFF));
            out.push_back(static_cast<uint8_t>(((encoded >> 4) & 0xF0) |
                                               (bestLen - LZ_MIN_MATCH)));

            for (size_t i = 0; i < bestLen; ++i) insert(pos + i);

            pos += bestLen;
        } else {
            out[flagPos] |= flagBit;  // mark as literal
            out.push_back(src[pos]);

            insert(pos);

            pos += 1;
        }

        flagBit = (flagBit == 0x80) ? 0 : static_cast<uint8_t>(flagBit << 1);
    }

    return !out.empty();
}

bool ConfigLoader::decompress(const uint8_t* src, size_t srcLen, uint8_t* dst,
                              size_t dstLen) {
    if (src == nullptr || dst == nullptr || dstLen == 0) return false;

    size_t sp = 0;
    size_t dp = 0;

    uint8_t flags = 0;
    uint8_t flagBit = 0;

    while (dp < dstLen) {
        if (flagBit == 0) {
            if (sp >= srcLen) return false;
            flags = src[sp++];
            flagBit = 1;
        }

        if (flags & flagBit) {
            if (sp >= srcLen) return false;
            dst[dp++] = src[sp++];
        } else {
            if (sp + 1 >= srcLen) return false;

            const uint8_t b0 = src[sp++];
            const uint8_t b1 = src[sp++];

            const size_t dist = (static_cast<size_t>(b0) |
                                 (static_cast<size_t>(b1 & 0xF0) << 4)) +
                                1;
            const size_t mlen = static_cast<size_t>(b1 & 0x0F) + LZ_MIN_MATCH;

            if (dist > dp) return false;           // reference before start
            if (dp + mlen > dstLen) return false;  // would overrun

            size_t from = dp - dist;
            for (size_t i = 0; i < mlen; ++i) dst[dp++] = dst[from + i];
        }

        flagBit = (flagBit == 0x80) ? 0 : static_cast<uint8_t>(flagBit << 1);
    }

    return dp == dstLen;
}

// Low level SPI flash access

ConfigLoader::ConfigLoader(uint8_t csPin, SPIClass& spi)
    : _csPin(csPin), _spi(spi), _settings(SPI_CLOCK_HZ, MSBFIRST, SPI_MODE0) {}

void ConfigLoader::select() {
    _spi.beginTransaction(_settings);
    digitalWriteFast(_csPin, LOW);
}

void ConfigLoader::deselect() {
    digitalWriteFast(_csPin, HIGH);
    _spi.endTransaction();
}

void ConfigLoader::sendAddress(uint32_t addr) {
    // 24 bit addressing, enough for chips up to 16 MiB.
    _spi.transfer(static_cast<uint8_t>((addr >> 16) & 0xFF));
    _spi.transfer(static_cast<uint8_t>((addr >> 8) & 0xFF));
    _spi.transfer(static_cast<uint8_t>(addr & 0xFF));
}

uint8_t ConfigLoader::readStatus() {
    select();
    _spi.transfer(CMD_READ_STATUS1);
    const uint8_t status = _spi.transfer(0x00);
    deselect();

    return status;
}

bool ConfigLoader::waitUntilReady(uint32_t timeoutMs) {
    const uint32_t start = millis();

    while ((readStatus() & STATUS_BUSY) != 0) {
        if (millis() - start > timeoutMs) return false;
        yield();
    }

    return true;
}

bool ConfigLoader::writeEnable() {
    select();
    _spi.transfer(CMD_WRITE_ENABLE);
    deselect();

    return (readStatus() & STATUS_WEL) != 0;
}

bool ConfigLoader::flashRead(uint32_t addr, uint8_t* buf, size_t len) {
    if (!_ready || buf == nullptr) return false;
    if (len == 0) return true;
    if (addr + len > FLASH_SIZE) return false;

    if (!waitUntilReady(PROGRAM_TIMEOUT_MS)) return false;

    select();
    _spi.transfer(CMD_READ_DATA);
    sendAddress(addr);

    // In-place transfer: what we send during the data phase is ignored by
    // the chip, and buf is overwritten with the bytes read back.
    _spi.transfer(buf, len);

    deselect();

    return true;
}

bool ConfigLoader::flashWrite(uint32_t addr, const uint8_t* buf, size_t len) {
    if (!_ready || buf == nullptr) return false;
    if (len == 0) return true;
    if (addr + len > FLASH_SIZE) return false;

    uint8_t page[PAGE_SIZE];
    size_t offset = 0;

    while (offset < len) {
        const uint32_t target = addr + offset;
        const size_t roomInPage = PAGE_SIZE - (target % PAGE_SIZE);
        const size_t chunk = std::min(roomInPage, len - offset);

        if (!waitUntilReady(PROGRAM_TIMEOUT_MS)) return false;
        if (!writeEnable()) return false;

        // Copy out, because the in-place transfer would clobber the caller's
        // buffer with the bytes shifted back from the chip.
        memcpy(page, buf + offset, chunk);

        select();
        _spi.transfer(CMD_PAGE_PROGRAM);
        sendAddress(target);
        _spi.transfer(page, chunk);
        deselect();

        if (!waitUntilReady(PROGRAM_TIMEOUT_MS)) return false;

        offset += chunk;
    }

    return true;
}

bool ConfigLoader::eraseSector(uint32_t addr) {
    if (!_ready) return false;
    if (addr + SECTOR_SIZE > FLASH_SIZE) return false;

    if (!waitUntilReady(ERASE_TIMEOUT_MS)) return false;
    if (!writeEnable()) return false;

    select();
    _spi.transfer(CMD_SECTOR_ERASE_4K);
    sendAddress(addr);
    deselect();

    return waitUntilReady(ERASE_TIMEOUT_MS);
}

// Public API

bool ConfigLoader::begin() {
    pinMode(_csPin, OUTPUT);
    digitalWriteFast(_csPin, HIGH);

    _spi.begin();
    delay(10);  // Let the chip come up after power on

    // Wake the chip in case it was left in deep power down.
    select();
    _spi.transfer(CMD_RELEASE_POWER_DOWN);
    deselect();
    delayMicroseconds(50);

    // Read the JEDEC ID: manufacturer, memory type, capacity.
    uint8_t id[3];

    select();
    _spi.transfer(CMD_JEDEC_ID);
    id[0] = _spi.transfer(0x00);
    id[1] = _spi.transfer(0x00);
    id[2] = _spi.transfer(0x00);
    deselect();

    _jedecId = (static_cast<uint32_t>(id[0]) << 16) |
               (static_cast<uint32_t>(id[1]) << 8) | id[2];

    // All ones or all zeros means nothing is answering on this chip select.
    if (_jedecId == 0x000000 || _jedecId == 0xFFFFFF) {
        _ready = false;
        return false;
    }

    // Capacity byte is log2 of the size in bytes for every part that uses
    // this command set (0x14 = 1 MiB, 0x15 = 2 MiB, 0x18 = 16 MiB ...).
    if (id[2] < 0x10 || id[2] > 0x1A) {
        _ready = false;
        return false;
    }

    _capacity = 1UL << id[2];

    if (_capacity < FLASH_SIZE) {
        _ready = false;
        return false;
    }

    _ready = true;

    // A chip stuck busy at startup means there is a wiring or power problem.
    if (!waitUntilReady(ERASE_TIMEOUT_MS)) {
        _ready = false;
        return false;
    }

    return true;
}

bool ConfigLoader::writeConfig(const std::string& json) {
    if (!_ready) return false;
    if (json.empty()) return false;
    if (json.size() > MAX_CONFIG_SIZE) return false;

    // Compress JSON here.
    std::vector<uint8_t> compressed;

    if (!compress(reinterpret_cast<const uint8_t*>(json.data()), json.size(),
                  compressed)) {
        return false;
    }

    ConfigHeader header{};

    header.magic = MAGIC;
    header.formatVersion = FORMAT_VERSION;
    header.reserved = 0;
    header.compressedSize = compressed.size();
    header.uncompressedSize = json.size();

    header.crc32 =
        crc32(reinterpret_cast<const uint8_t*>(json.data()), json.size());

    // Erase enough sectors to hold header + compressed data.
    const uint32_t totalSize =
        sizeof(ConfigHeader) + static_cast<uint32_t>(compressed.size());

    if (CONFIG_ADDR + totalSize > FLASH_SIZE) return false;

    const uint32_t sectorCount = (totalSize + SECTOR_SIZE - 1) / SECTOR_SIZE;

    for (uint32_t i = 0; i < sectorCount; ++i) {
        if (!eraseSector(CONFIG_ADDR + i * SECTOR_SIZE)) return false;
    }

    // Write the payload first and the header last. If power is lost partway
    // through, the magic number is still erased (0xFFFFFFFF), so the partial
    // record is rejected rather than read back as valid.
    if (!flashWrite(CONFIG_ADDR + sizeof(header), compressed.data(),
                    compressed.size())) {
        return false;
    }

    if (!flashWrite(CONFIG_ADDR, reinterpret_cast<const uint8_t*>(&header),
                    sizeof(header))) {
        return false;
    }

    // Verify by reading the configuration back.
    const std::string verify = readConfig();

    return verify == json;
}

std::string ConfigLoader::readConfig() {
    if (!_ready) return {};

    ConfigHeader header{};

    if (!readHeader(header)) return {};
    if (!validateHeader(header)) return {};

    if (CONFIG_ADDR + sizeof(header) + header.compressedSize > FLASH_SIZE) {
        return {};
    }

    std::vector<uint8_t> compressed(header.compressedSize);

    if (!flashRead(CONFIG_ADDR + sizeof(header), compressed.data(),
                   compressed.size())) {
        return {};
    }

    std::vector<uint8_t> decompressed(header.uncompressedSize);

    if (!decompress(compressed.data(), compressed.size(), decompressed.data(),
                    decompressed.size())) {
        return {};
    }

    // Validate CRC.
    if (crc32(decompressed.data(), decompressed.size()) != header.crc32) {
        return {};
    }

    return std::string(reinterpret_cast<char*>(decompressed.data()),
                       decompressed.size());
}

bool ConfigLoader::hasValidConfig() {
    if (!_ready) return false;

    ConfigHeader header{};

    if (!readHeader(header)) return false;

    return validateHeader(header);
}

bool ConfigLoader::clearConfig() {
    if (!_ready) return false;

    // Work out how many sectors the stored record actually occupies, so a
    // large configuration is not left half erased.
    uint32_t sectorCount = 1;

    ConfigHeader header{};

    if (readHeader(header) && validateHeader(header)) {
        const uint32_t totalSize = sizeof(ConfigHeader) + header.compressedSize;
        sectorCount = (totalSize + SECTOR_SIZE - 1) / SECTOR_SIZE;
    }

    // Erase the header sector first, so an interrupted clear still leaves an
    // invalid record rather than a valid looking one.
    for (uint32_t i = 0; i < sectorCount; ++i) {
        if (!eraseSector(CONFIG_ADDR + i * SECTOR_SIZE)) return false;
    }

    return true;
}

bool ConfigLoader::readHeader(ConfigHeader& header) {
    return flashRead(CONFIG_ADDR, reinterpret_cast<uint8_t*>(&header),
                     sizeof(header));
}

bool ConfigLoader::validateHeader(const ConfigHeader& header) {
    if (header.magic != MAGIC) return false;

    if (header.formatVersion != FORMAT_VERSION) return false;

    if (header.compressedSize == 0) return false;

    if (header.uncompressedSize == 0) return false;

    if (header.compressedSize > FLASH_SIZE) return false;

    if (header.uncompressedSize > MAX_CONFIG_SIZE) return false;

    return true;
}