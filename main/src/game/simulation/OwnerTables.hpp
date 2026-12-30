/* game/simulation/OwnerTables.hpp - the table object at 0x731EF8 (a guess: the name is not in the game; it holds a block pool at
   +0x00, the creation-free counter at +0x18, and the counter tables that ClearOwnerTables (0x46BCD0) zeroes; the catapults free
   their blocks to the pool at 0x731EF8). Its constructor is 0x46B620. */
#ifndef S4R_OWNERTABLES_HPP
#define S4R_OWNERTABLES_HPP

#include "msvc6.h"
#include "util/BlockPool.hpp"

namespace io {
class CMapFile;
}

namespace game::simulation {

struct OwnerTables {
    /* +0x00..+0x17: the block pool (util::BlockPool) */
    util::BlockPool pool;
    /* +0x18: a counter that ClearOwnerTables zeroes (its use is not known) */
    uint32_t        counter18;
    /* +0x1C..+0x15F: the uint16 counters of the owners (see RemoveFromOwnerBucket.hpp), zeroed by ClearOwnerTables */
    union {
        uint8_t     counters1C[0x144];
        uint16_t    counters[0x144 / 2]; /* three per (kind, player): [3 * (kind + 6 * player) + weight] */
    };
    /* +0x160..+0x1CB: a second table, zeroed by ClearOwnerTables */
    union {
        uint8_t     tables160[0x6C];
        uint16_t    bucketHeads[0x6C / 2]; /* the head ids of the buckets: [kind + 6 * player] */
    };

    /* 0x46B620 (thiscall, no arguments; ret 0; returns this): the constructor. It builds a list of ten block sizes (0x140, 0xC4,
       0xC4, 0xC4, 0xD4, 0x128, 0xD4, 0xD4, 0xD4, 0x140), takes the largest as the block size of the pool (blocks of 0x20 per
       chunk, no debug), frees the list and clears the tables (ClearOwnerTables). */
    static OwnerTables &Instance() { return *reinterpret_cast<OwnerTables *>(&util::BlockPool::Instance()); } /* 0x731EF8 */

    OwnerTables *Construct();

    /* 0x46C2D0 (thiscall, four stack arguments: player, type, x, y; ret 0x10; returns the id in eax): NearestOfBucket (the name is a
       guess; the object is taken as OwnerTables by its +0x160 table). See OwnerTables_NearestOfBucket.cpp. */
    uint32_t NearestOfBucket(int32_t player, int32_t type, int32_t x, int32_t y);

    /* 0x46B990 (thiscall, one stack argument: the map file; ret 4): the vehicle chunk 0xA6 of a save (OwnerTables_LoadVehicles.cpp).
       Clears the tables first, then reads the chunk through an istringstream. */
    void LoadVehicles(io::CMapFile &file);
};

static_assert(offsetof(OwnerTables, counter18) == 0x18, "OwnerTables::counter18");
static_assert(offsetof(OwnerTables, counters1C) == 0x1C, "OwnerTables::counters1C");
static_assert(offsetof(OwnerTables, tables160) == 0x160, "OwnerTables::tables160");
static_assert(offsetof(OwnerTables, counters) == 0x1C, "OwnerTables::counters");
static_assert(offsetof(OwnerTables, bucketHeads) == 0x160, "OwnerTables::bucketHeads");
static_assert(sizeof(OwnerTables) == 0x1CC, "OwnerTables size");

} /* namespace game::simulation */

/* the hook entry (thiscall, no arguments; ret 0; returns self) */
game::simulation::OwnerTables *CC_THISCALL S4R_OwnerTables_Construct(game::simulation::OwnerTables *self); /* 0x46B620 */
void CC_THISCALL S4R_OwnerTables_LoadVehicles(game::simulation::OwnerTables *self, io::CMapFile *file); /* 0x46B990 (ret 4) */
uint32_t CC_THISCALL S4R_OwnerTables_NearestOfBucket(game::simulation::OwnerTables *self, int32_t player, int32_t type, int32_t x, int32_t y); /* 0x46C2D0 (ret 0x10) */

#endif
