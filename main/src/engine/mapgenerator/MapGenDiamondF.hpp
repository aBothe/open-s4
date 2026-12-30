/*
 * MapGenDiamondF.hpp - a MapGenDiamond with the vtable 0x1A8080A4 (slots: Flood 0x1A801A40, Stamp 0x1A803120, 0x1A803000)
 * and 0x3D bytes (constructor 0x1A802F60, nine arguments). The ninth argument's role in the base is the grid; the fifth
 * argument is stored as a flag byte at +0x3C. The midpoint and the float are computed like MapGenDiamondD, with 20.0f.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDF_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDF_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenDiamond.hpp"

namespace engine {
namespace mapgenerator {

class MapGenDiamondF : public MapGenDiamond {
public:
    /* 0x1A802F60 (thiscall, ret 0x24): MapGenDiamond::Construct(left, top, right, bottom, paintValue, margin, side, grid), (the vtable is 0x1A8080A4),
     * Flag = (byte)flag, HalfSum = ((X1 - X0) + (Y1 - Y0)) / 2, MidX, MidY, Ratio = 20.0f / HalfSum. Returns this. */
    MapGenDiamondF *Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t flag,
                              int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid);

    /* 0x1A803120 (thiscall, ret 8; vtable slot 1): MarkCell(x, y); the cell at y * Side + x gets kind = (byte)PaintValue
     * when it differs, and its value is raised by one */
    void Stamp(int32_t x, int32_t y);
    void MarkCell(int32_t x, int32_t y) override { Stamp(x, y); }

    /* 0x1A803000 (thiscall, ret 8; vtable slot 2 of 0x1A8080A4): Grid->Set(x - OriginX, y - OriginY, 1). When Flag is set:
     * d = |x - MidX| + |y - MidY|. If d * Ratio >= 20.0f the cell at y * Side + x gets its value raised by one; otherwise one
     * LCG step gives remainder = (seed >> 16) % 3 (unsigned) and the value becomes (byte)truncate(20.0 - d * Ratio + remainder + value). */
    void ShadeCell(int32_t x, int32_t y);
    void VisitCell(int32_t x, int32_t y) override { ShadeCell(x, y); }

    int32_t HalfSum; /* +0x2C */
    int32_t MidX;    /* +0x30 */
    int32_t MidY;    /* +0x34 */
    float   Ratio;   /* +0x38 */
    uint8_t Flag;    /* +0x3C */
};

static_assert(offsetof(MapGenDiamondF, HalfSum) == 0x2C, "MapGenDiamondF::HalfSum");
static_assert(offsetof(MapGenDiamondF, Ratio) == 0x38, "MapGenDiamondF::Ratio");
static_assert(offsetof(MapGenDiamondF, Flag) == 0x3C, "MapGenDiamondF::Flag");
static_assert(sizeof(MapGenDiamondF) == 0x40, "MapGenDiamondF size");

} /* namespace mapgenerator */
} /* namespace engine */

#endif
