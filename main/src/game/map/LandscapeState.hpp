/* game/map/LandscapeState.hpp - LandscapeState (name is a guess): the grids of the loaded map and the tables that go with
   them, 0x681CE8 to 0x6829B0 in the exe, all zero at the start. The exe's layout is kept, as the stride tables are read
   past one another. The accessors of Landscape, WalkTables and CWorldManager name each field. A variable of the rebuild now
   (engine/MovedGlobals.cpp). */
#ifndef S4R_GAME_MAP_LANDSCAPESTATE_HPP
#define S4R_GAME_MAP_LANDSCAPESTATE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::map {

struct MapCell;

struct LandscapeState {
    static LandscapeState &Instance() { return s_instance; }

    uint8_t  exitReleaseFlags;          /* CWorldManager: a bit set means that the exit release already ran */
    uint8_t  exitReleaseFlagsSecond;
    uint8_t  unused1CF0[0x6];
    uint8_t  *cellFlags;
    uint8_t  unused1CF8[0x4];
    uint8_t  kindFlags[0x100];          /* one byte per terrain kind */
    uint8_t  unused1DFC[0x4];
    uint16_t *tileIds;
    uint32_t worldManagerVtable;        /* the global CWorldManager object, a vtable pointer only */
    uint8_t  *stepFlags;
    uint16_t *passWords;
    uint8_t  *levelBytes;
    uint8_t  unused1E1C[0xC];
    int32_t  beforeNearStrides;         /* the entry before nearStrides, read by index 1 .. 6 */
    int32_t  nearStrides[12];           /* the six neighbour offsets, twice (NeighbourStrides::FillSixStrides) */
    void     *chainTail;                /* CWorldManager::ChainTail */
    uint8_t  unused1E58[0x4];
    int32_t  ringStrides[721];          /* the offsets of the discs up to radius 15 (NeighbourStrides::FillRingStrides) */
    uint16_t *objectStore;
    MapCell  *cells;
    uint16_t *cellWords;
    int32_t  mapSize;                   /* the map is square: its width and height in cells */
    int32_t  cellCount;                 /* a cell at or above it is not checked */

private:
    static LandscapeState s_instance;
};

inline LandscapeState LandscapeState::s_instance{};

static_assert(offsetof(LandscapeState, exitReleaseFlags) == 0x0, "LandscapeState::exitReleaseFlags");
static_assert(offsetof(LandscapeState, exitReleaseFlagsSecond) == 0x1, "LandscapeState::exitReleaseFlagsSecond");
static_assert(offsetof(LandscapeState, cellFlags) == 0x8, "LandscapeState::cellFlags");
static_assert(offsetof(LandscapeState, kindFlags) == 0x10, "LandscapeState::kindFlags");
static_assert(offsetof(LandscapeState, tileIds) == 0x114, "LandscapeState::tileIds");
static_assert(offsetof(LandscapeState, worldManagerVtable) == 0x118, "LandscapeState::worldManagerVtable");
static_assert(offsetof(LandscapeState, stepFlags) == 0x11C, "LandscapeState::stepFlags");
static_assert(offsetof(LandscapeState, passWords) == 0x120, "LandscapeState::passWords");
static_assert(offsetof(LandscapeState, levelBytes) == 0x124, "LandscapeState::levelBytes");
static_assert(offsetof(LandscapeState, beforeNearStrides) == 0x134, "LandscapeState::beforeNearStrides");
static_assert(offsetof(LandscapeState, nearStrides) == 0x138, "LandscapeState::nearStrides");
static_assert(offsetof(LandscapeState, chainTail) == 0x168, "LandscapeState::chainTail");
static_assert(offsetof(LandscapeState, ringStrides) == 0x170, "LandscapeState::ringStrides");
static_assert(offsetof(LandscapeState, objectStore) == 0xCB4, "LandscapeState::objectStore");
static_assert(offsetof(LandscapeState, cells) == 0xCB8, "LandscapeState::cells");
static_assert(offsetof(LandscapeState, cellWords) == 0xCBC, "LandscapeState::cellWords");
static_assert(offsetof(LandscapeState, mapSize) == 0xCC0, "LandscapeState::mapSize");
static_assert(offsetof(LandscapeState, cellCount) == 0xCC4, "LandscapeState::cellCount");
static_assert(sizeof(LandscapeState) == 0xCC8, "LandscapeState");

} // namespace game::map

#endif
