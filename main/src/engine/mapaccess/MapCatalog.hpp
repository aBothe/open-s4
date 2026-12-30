/*
 * MapCatalog.hpp - engine::mapaccess::MapCatalog, the players and player setups of the open map (the static object of
 * MapAccess.dll at 0x19C09CF8). Filled by MapReader::Open from the player and setup chunks of the file.
 *
 * The layout is the original's, overlaps included, because the file data is copied into it without range checks:
 *   +0x000 + 33 * s           the name of setup s (s = 0..9); the names of setups 8 and 9 overlap record 0
 *   +0x11D + 45 * p           the record of player p (p = 1..8; slot 0 is not used)
 *   +0x2B0 + 16 * s + 2 * p   the two cell bytes of setup s and player p: flag2, then flag1
 *   +0x354, +0x358            the number of players and of setups
 * The record count comes from the file unchecked; a count above 8 runs into the cells (bug of the original kept).
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPCATALOG_HPP
#define S4R_ENGINE_MAPACCESS_MAPCATALOG_HPP

#include "msvc6.h"

namespace engine {
namespace mapaccess {

class MapCatalog {
public:
#pragma pack(push, 1)
    struct Record {
        uint32_t a;        /* the first output of MA_GetPlayerData (the game reads it as the race) */
        uint32_t b;        /* start position, x */
        uint32_t c;        /* start position, y */
        char name[33];
    };
#pragma pack(pop)

    static constexpr unsigned kSetupNameBytes = 33;
    static constexpr unsigned kSetupCount = 10;

    uint8_t  setupNames[0x11D];
    Record   records[9];
    uint8_t  setupCells[0x354 - 0x2B2];
    uint32_t recordCount;
    uint32_t setupCount;

    /* 0x19C028B0: one player and one setup, every record b = c = 0x80 with an empty name, every cell flag1 = 1 and
       flag2 = 0. Runs at the start of every open */
    void Reset();

    /* 0x19C02DD0 (thiscall, eight stack arguments; ret 0x20): the player chunk. Reads packedSize bytes into buffer,
       unpacks them there and copies recordCountFromFile records to players 1.. Returns the ReadFile result */
    int ReadRecords(uint8_t *buffer, void *file, unsigned packedSize, int unpackedSize, unsigned recordCountFromFile);

    /* 0x19C02EA0 (thiscall, eight stack arguments; ret 0x20): a setup chunk, its name and 2 * recordCount cell bytes.
       Returns the ReadFile result, or 0 (nothing read) for an index of 10 or more */
    int ReadSetup(uint8_t *buffer, void *file, unsigned index, unsigned packedSize, int unpackedSize);

    Record &RecordAt(unsigned player) { return records[player]; }
    char *SetupName(unsigned setup) { return reinterpret_cast<char *>(setupNames) + kSetupNameBytes * setup; }
    uint8_t &Flag2(unsigned player, unsigned setup) { return setupCells[static_cast<int>(16 * setup + 2 * player) - 2]; } /* player 1 first */
    uint8_t &Flag1(unsigned player, unsigned setup) { return setupCells[static_cast<int>(16 * setup + 2 * player) - 1]; }
};

static_assert(sizeof(MapCatalog::Record) == 45, "MapCatalog::Record is 45 bytes");
static_assert(offsetof(MapCatalog, setupNames) == 0, "MapCatalog::setupNames");
static_assert(offsetof(MapCatalog, records) == 0x11D, "MapCatalog::records");
static_assert(offsetof(MapCatalog, setupCells) == 0x2B2, "MapCatalog::setupCells");
static_assert(offsetof(MapCatalog, recordCount) == 0x354, "MapCatalog::recordCount");
static_assert(sizeof(MapCatalog) == 0x35C, "MapCatalog");

} /* namespace mapaccess */
} /* namespace engine */

#endif
