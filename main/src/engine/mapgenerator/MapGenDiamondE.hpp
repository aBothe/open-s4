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

namespace engine {
namespace mapgenerator {

class MapGenDiamondE : public MapGenDiamond {
public:
    /* 0x1A8067C0 (thiscall, ret 0x2C): MapGenDiamond::Construct(a1, a2, a3, a4, a8, a9, a10, a11), then vtable 0x1A8080E8,
     * [+0x2C] = a5, [+0x30] = a6, [+0x34] = a7. Returns this. */
    MapGenDiamondE *Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7,
                              int32_t a8, int32_t a9, int32_t a10, WordGrid *a11);

    int32_t Value2C; /* +0x2C: the fifth argument */
    int32_t Value30; /* +0x30: the sixth argument */
    int32_t Value34; /* +0x34: the seventh argument */
};

static_assert(offsetof(MapGenDiamondE, Value2C) == 0x2C, "MapGenDiamondE::Value2C");
static_assert(offsetof(MapGenDiamondE, Value34) == 0x34, "MapGenDiamondE::Value34");
static_assert(sizeof(MapGenDiamondE) == 0x38, "MapGenDiamondE size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunk (the replacement installed at 0x1A8067C0) */
engine::mapgenerator::MapGenDiamondE *CC_THISCALL MapGenHook_MapGenDiamondE_Construct(engine::mapgenerator::MapGenDiamondE *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7,
    int32_t a8, int32_t a9, int32_t a10, engine::mapgenerator::WordGrid *a11);

#endif
