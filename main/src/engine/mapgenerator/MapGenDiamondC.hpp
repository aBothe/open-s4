/*
 * MapGenDiamondC.hpp - a MapGenDiamondB with the vtable 0x1A8080DC (constructor 0x1A8065D0, which calls 0x1A802B40).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDC_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDC_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenDiamondB.hpp"

namespace engine {
namespace mapgenerator {

class MapGenDiamondC : public MapGenDiamondB {
public:
    /* 0x1A8065D0 (thiscall, ret 0x1C): MapGenDiamondB::Construct with the same seven arguments, then vtable 0x1A8080DC */
    MapGenDiamondC *Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, WordGrid *a7);

    /* 0x1A806680 (thiscall, ret 8; vtable slot 2 of 0x1A8080DC per the listing of the vtables, owner not confirmed):
     * the best (lowest) value among the six neighbours of (x, y) that are set in Grid (as RelaxCell does, starting at 0xFF).
     * If best is below 0xFA, the cell gets best + 3 + ((next seed >> 16) & 1) (one LCG step), else best. Then its kind is
     * 0x20 when its value is below the threshold byte of TerrainPasses::HeightThreshold(), else 0x80. */
    void Settle(int32_t x, int32_t y);
};

static_assert(sizeof(MapGenDiamondC) == 0x5C, "MapGenDiamondC size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunk (the replacement installed at 0x1A8065D0) */
engine::mapgenerator::MapGenDiamondC *CC_THISCALL MapGenHook_MapGenDiamondC_Construct(engine::mapgenerator::MapGenDiamondC *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, engine::mapgenerator::WordGrid *a7);
/* hook thunk (the replacement installed at 0x1A806680) */
void CC_THISCALL MapGenHook_MapGenDiamondC_Settle(engine::mapgenerator::MapGenDiamondC *self, int32_t x, int32_t y);

#endif
