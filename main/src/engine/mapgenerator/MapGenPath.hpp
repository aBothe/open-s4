/*
 * MapGenPath.hpp - engine::mapgenerator::MapGenPath: the segment walk and the trace of MapGenerator.dll (image base 0x1A800000).
 * The walk and the trace work over the global grids of TerrainPasses (cells of 4 bytes, the kind in byte 1) and the two random
 * sources: the state at 0x1A80907C (TerrainPasses::Random) and the table of MapGenRandomSource at 0x1A809080.
 *
 * Globals (read through the accessors below):
 *   0x1A809030 divisor (byte), 0x1A80812C number of tries (dword); the map side and the grids are TerrainPasses'.
 * Functions:
 *   0x1A807080 Walk (thiscall, ret 0x10; the this pointer is not used)
 *   0x1A807780 Trace (cdecl, ret 0)
 *   0x1A8075F0 CountFreeNeighbours (cdecl, ret 0)
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENPATH_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENPATH_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class MapGenPath {
public:
    /* an x87 extended value kept in memory between two steps (10 bytes, the layout of fstp tbyte) */
    struct Ext80 {
        uint8_t Bytes[10];
    };
    static_assert(sizeof(Ext80) == 10, "MapGenPath::Ext80 size");

    /* the divisor of the generator's random draw (byte at 0x1A809030) */
    static uint8_t &Divisor() { return *reinterpret_cast<uint8_t *>(0x1A809030u); }
    /* the number of tries of Trace (dword at 0x1A80812C) */
    static int32_t &TryCount() { return *reinterpret_cast<int32_t *>(0x1A80812Cu); }

    /* 0x1A807080 (thiscall, ret 0x10): walks from (x1, y1) towards (x2, y2): each step is one of the six neighbours chosen by the
     * distances, the cells on the way get their kinds, and Trace is called when the walk is stuck. The this pointer is unused. */
    static void Walk(int32_t x1, int32_t y1, int32_t x2, int32_t y2);
    /* 0x1A807780 (cdecl, ret 0): draws random points near (x, y) on the random source 0x1A809080 until a free cell with one free
     * neighbour is found, then draws the second point and writes a line of kinds 0 between the two points. */
    static void Trace(int32_t x, int32_t y);
    /* 0x1A8075F0 (cdecl, ret 0): counts the neighbours of the cell (x, y) at index that are of kind 0 or 0x60 .. 0x63, among
     * up-left, up, right, down-right, down and left; a neighbour outside the grid counts as nothing. */
    static int32_t CountFreeNeighbours(int32_t x, int32_t y, int32_t index);

private:
    /* the DLL's import slots that the float helpers call through: _ftol (0x1A808004) and _CIpow (0x1A808008) */
    static void *&FtolSlot();
    static void *&PowSlot();

    /* the generator's random state: one LCG step (the state and the number of draws), returns the new state */
    static uint32_t StepState();
    /* the remainder of the high word of a new state by the divisor (the draw of the walk and the trace) */
    static uint32_t DrawRemainder();

    /* sqrt(a*a + b*b) truncated (the original's _CIpow and _ftol calls) */
    static int32_t SquaredDistance(int32_t a, int32_t b);
    /* sqrt(a*a + b*b) * 0.25 truncated */
    static int32_t QuarterDistance(int32_t a, int32_t b);
    /* the rounded coordinate of base + k*slope (k signed), in the original's order: product, sum, + 0.5f, truncation */
    static int32_t RoundCoordinate(const Ext80 &slope, int32_t base, int32_t k);
    /* num / den as an x87 extended value */
    static void StoreRatio(Ext80 &out, int32_t num, int32_t den);
};

} /* namespace mapgenerator */
} /* namespace engine */

/* ---- thunks: the original calling convention and ret N of each entry (used by the hook table) ---- */
namespace engine {
namespace mapgenerator {
void CC_THISCALL MapGenHook_MapGenPath_Walk(void *self, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void CC_CDECL MapGenHook_MapGenPath_Trace(int32_t x, int32_t y);
int32_t CC_CDECL MapGenHook_MapGenPath_CountFreeNeighbours(int32_t x, int32_t y, int32_t index);
} /* namespace mapgenerator */
} /* namespace engine */

#endif
