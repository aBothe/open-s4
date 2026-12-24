/*
 * MapGenLcg.hpp - the linear congruential generator of MapGenerator.dll. The DLL global at 0x1A80907C holds a pointer to
 * the state: +0 seed, +4 count of steps. Next() is the step used by every generator function of the DLL.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENLCG_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENLCG_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class MapGenLcg {
public:
    /* the state the DLL global at 0x1A80907C points to (read on every call, never copied) */
    static MapGenLcg *Current();

    /* one step: count++; seed = seed * 0x6C078965 + 1; returns the new seed (the callers use its high word) */
    uint32_t Next();

    /* 0x1A801B90 (stdcall, ret 8; ecx is not read). Takes two absolute extents, draws one value from Next() and
     * returns 1, 2 or 3 (-1 when the percentage is 100 or more, which the listing allows but Next() % 100 never gives).
     * The split point is 80 - 100 * (min / max) truncated, the x87 chain is inlined in ChoppedSplit(). */
    static int32_t PickBranch(int32_t a, int32_t b);

    uint32_t Seed;  /* +0 */
    uint32_t Count; /* +4 */
};

static_assert(offsetof(MapGenLcg, Seed) == 0x0, "MapGenLcg::Seed");
static_assert(offsetof(MapGenLcg, Count) == 0x4, "MapGenLcg::Count");
static_assert(sizeof(MapGenLcg) == 0x8, "MapGenLcg size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunk (the replacement installed at 0x1A801B90) */
int32_t CC_STDCALL MapGenHook_MapGenLcg_PickBranch(int32_t a, int32_t b);

#endif
