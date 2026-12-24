/*
 * MapGenPointList.hpp - a list of MapGenerator.dll with a count at +0 and two int arrays at +4 and +8 (names are guesses:
 * the arrays are used as x and y by the list walker at 0x1A807040, which is not ported yet).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENPOINTLIST_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENPOINTLIST_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {
namespace mapgenerator {

class MapGenPointList {
public:
    /* 0x1A807020: thiscall, ret 0. Frees the array at +4, then the array at +8. The count is not changed. */
    void ReleaseArrays();
    /* 0x1A807040: thiscall, ret 0. For each consecutive pair of points i, i+1 (i below count-1) calls MapGenPath::Walk with
     * (xs[i], ys[i], xs[i+1], ys[i+1]). The count is read again on every step, as the original does. */
    void WalkSegments();
    /* 0x1A806BB0: thiscall, ret 8. Two-point list: xs and ys are 2 entries (operator new, 8 bytes each). The point is flood-searched
     * (only when it is off the border) and the nearest clear cell found by FindClearCell is stored as entry 1; entry 0 is the
     * original point. count = 2, or 0 when a search fails. Returns this. */
    MapGenPointList *InitPair(int32_t x, int32_t y);
    /* 0x1A806CF0: thiscall, ret 0xC. Path of n points (arrays of n dwords). Returns this, count = n (0 when the first flood fails
     * or when a point is not stepped; see the listing comments in the .cpp). */
    MapGenPointList *InitPath(int32_t x, int32_t y, int32_t n);
    /* 0x1A807460: stdcall, ret 8 (the ecx it is given by callers is never read). Breadth-first search over the cells from
     * (x, y) on the W*W table (W = global 0x1A809034): six neighbours, a 1024-entry ring queue, a visited buffer from malloc.
     * Returns the index of the first newly reached cell whose terrain kind byte is 0, or -1 when there is none. */
    static int32_t FindClearCell(int32_t x, int32_t y);
    /* the float scale of the coordinate conversion: global at 0x1A809050 (a float, set at run time) */
    static float &Scale() { return *reinterpret_cast<float *>(static_cast<uintptr_t>(0x1A809050u)); }

    int32_t count; /* +0x00 */
    int32_t *xs;   /* +0x04 */
    int32_t *ys;   /* +0x08 */
};

static_assert(offsetof(MapGenPointList, count) == 0x00, "MapGenPointList::count");
static_assert(offsetof(MapGenPointList, xs) == 0x04, "MapGenPointList::xs");
static_assert(offsetof(MapGenPointList, ys) == 0x08, "MapGenPointList::ys");

} /* namespace mapgenerator */
} /* namespace engine */

namespace engine {
namespace mapgenerator {
void CC_THISCALL MapGenHook_MapGenPointList_ReleaseArrays(MapGenPointList *self);
void CC_THISCALL MapGenHook_MapGenPointList_WalkSegments(MapGenPointList *self);
MapGenPointList *CC_THISCALL MapGenHook_MapGenPointList_InitPair(MapGenPointList *self, int32_t x, int32_t y);
MapGenPointList *CC_THISCALL MapGenHook_MapGenPointList_InitPath(MapGenPointList *self, int32_t x, int32_t y, int32_t n);
int32_t CC_STDCALL MapGenHook_MapGenPointList_FindClearCell(int32_t x, int32_t y);
} /* namespace mapgenerator */
} /* namespace engine */

#endif
