/*
 * MapGenDiamondE.hpp - a MapGenDiamond with the vtable 0x1A8080E8 (a sub-table of 0x1A8080D8: Flood, MarkCell, 0x1A806820)
 * and 0x38 bytes (constructor 0x1A8067C0, eleven arguments).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDE_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenDiamond.hpp"
#include "engine/mapgenerator/MapGenPointTriple.hpp"

namespace engine {
namespace mapgenerator {

class MapGenDiamondE : public MapGenDiamond {
public:
    /* 0x1A8067C0 (thiscall, ret 0x2C): MapGenDiamond::Construct(left, top, right, bottom, paintValue, margin, side, grid), then vtable 0x1A8080E8,
     * [+0x2C] = firstId, [+0x30] = idCount, [+0x34] = rollPercent. Returns this. */
    MapGenDiamondE *Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t firstId, int32_t idCount, int32_t rollPercent,
                              int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid);

    /* 0x1A806820 (thiscall, ret 8; vtable slot 2 of 0x1A8080E8): Grid->Set(x - OriginX, y - OriginY, 1). Then one LCG step:
     * when (seed >> 16) % (100 - RollPercent) is not 0 the call ends. Otherwise every MapGenPointTriple of TripleTable()
     * (TripleCount() of them, the count read on each step) gets GetSecond(&tx, &ty): the call ends when any point is
     * within 6 of x in x or of y in y (|x - tx| < 7 or |y - ty| < 7). When the cell's kind & 0xF0 equals PaintValue and no
     * point was close, one more step gives id = FirstId + (seed >> 16) % IdCount, and MapObject()'s vtable slot 6 is
     * called with (x, y, id), then with (y, x, id) when DrawFlags() has bit 1, then (Side-1-y, Side-1-x, id) when it
     * has bit 2, and (Side-1-x, Side-1-y, id) when it has bits 1 and 2. */
    void Scatter(int32_t x, int32_t y);

    /* DLL globals used by Scatter (their owners are not identified yet): the table of MapGenPointTriple pointers at
     * 0x1A809068, its count (byte) at 0x1A809038 and the draw flags (byte) at 0x1A809054 */
    static MapGenPointTriple **&TripleTable() { return *reinterpret_cast<MapGenPointTriple ***>(0x1A809068u); }
    static uint8_t &TripleCount() { return *reinterpret_cast<uint8_t *>(0x1A809038u); }
    static uint8_t &DrawFlags() { return *reinterpret_cast<uint8_t *>(0x1A809054u); }

    int32_t FirstId; /* +0x2C: the first object id (the fifth argument) */
    int32_t IdCount; /* +0x30: the number of ids from FirstId (the sixth argument) */
    int32_t RollPercent; /* +0x34: the chance parameter (the seventh argument): the roll divisor is 100 - RollPercent */
};

static_assert(offsetof(MapGenDiamondE, FirstId) == 0x2C, "MapGenDiamondE::FirstId");
static_assert(offsetof(MapGenDiamondE, RollPercent) == 0x34, "MapGenDiamondE::RollPercent");
static_assert(sizeof(MapGenDiamondE) == 0x38, "MapGenDiamondE size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunk (the replacement installed at 0x1A8067C0) */
engine::mapgenerator::MapGenDiamondE *CC_THISCALL MapGenHook_MapGenDiamondE_Construct(engine::mapgenerator::MapGenDiamondE *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t firstId, int32_t idCount, int32_t rollPercent,
    int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid);
/* hook thunk (the replacement installed at 0x1A806820) */
void CC_THISCALL MapGenHook_MapGenDiamondE_Scatter(engine::mapgenerator::MapGenDiamondE *self, int32_t x, int32_t y);

#endif
