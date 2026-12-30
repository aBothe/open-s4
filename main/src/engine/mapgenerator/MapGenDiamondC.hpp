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
    /* 0x1A8065D0 (thiscall, ret 0x1C): MapGenDiamondB::Construct with the same seven arguments, (the vtable is 0x1A8080DC) */
    MapGenDiamondC *Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, WordGrid *grid);

    /* 0x1A806680 (thiscall, ret 8; vtable slot 2 of 0x1A8080DC):
     * the best (lowest) value among the six neighbours of (x, y) that are set in Grid (as RelaxCell does, starting at 0xFF).
     * If best is below 0xFA, the cell gets best + 3 + ((next seed >> 16) & 1) (one LCG step), else best. Then its kind is
     * 0x20 when its value is below the threshold byte of TerrainPasses::HeightThreshold(), else 0x80. */
    void Settle(int32_t x, int32_t y);
    void VisitCell(int32_t x, int32_t y) override { Settle(x, y); }

    /* 0x1A806610 (thiscall, ret 8; slot 1 of 0x1A8080DC): the cell at y * Side + x gets kind 0x10 and its value raised by 5
     * when its kind is 0x10 or 7; then Grid->Set(x - OriginX, y - OriginY, 1). */
    void MarkCell(int32_t x, int32_t y) override;
};

static_assert(sizeof(MapGenDiamondC) == 0x5C, "MapGenDiamondC size");

} /* namespace mapgenerator */
} /* namespace engine */

#endif
