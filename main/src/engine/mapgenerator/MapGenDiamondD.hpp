/*
 * MapGenDiamondD.hpp - a MapGenDiamond with the vtable 0x1A8080F8 and 0x3C bytes (constructor 0x1A806AD0).
 * It adds the half sum of the rectangle sides, the midpoint of the rectangle and a float (12 / half sum).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDD_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenDiamond.hpp"

namespace engine {
namespace mapgenerator {

class MapGenDiamondD : public MapGenDiamond {
public:
    /* 0x1A806AD0 (thiscall, ret 0x20): MapGenDiamond::Construct with all eight arguments, then vtable 0x1A8080F8,
     * HalfSum = ((X1 - X0) + (Y1 - Y0)) / 2, MidX = X0 + (X1 - X0) / 2, MidY = Y0 + (Y1 - Y0) / 2, Ratio = 12.0f / HalfSum
     * (single precision, computed on the x87 as the listing does). Returns this. */
    MapGenDiamondD *Construct(int32_t left, int32_t top, int32_t right, int32_t bottom,
                              int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid);

    /* 0x1A806B60 (thiscall, ret 8; vtable slot 2 of 0x1A8080F8): MarkCell(x, y), then Words()[y * Side + x] = (word)PaintValue */
    void PaintCell(int32_t x, int32_t y);

    /* the word buffer the DLL global at 0x1A809074 points to (one word per cell, row-major with Side) */
    static uint16_t *Words();

    int32_t HalfSum; /* +0x2C */
    int32_t MidX;    /* +0x30 */
    int32_t MidY;    /* +0x34 */
    float   Ratio;   /* +0x38 */
};

static_assert(offsetof(MapGenDiamondD, HalfSum) == 0x2C, "MapGenDiamondD::HalfSum");
static_assert(offsetof(MapGenDiamondD, MidX) == 0x30, "MapGenDiamondD::MidX");
static_assert(offsetof(MapGenDiamondD, MidY) == 0x34, "MapGenDiamondD::MidY");
static_assert(offsetof(MapGenDiamondD, Ratio) == 0x38, "MapGenDiamondD::Ratio");
static_assert(sizeof(MapGenDiamondD) == 0x3C, "MapGenDiamondD size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunks (the replacements installed at 0x1A806AD0 and 0x1A806B60) */
engine::mapgenerator::MapGenDiamondD *CC_THISCALL MapGenHook_MapGenDiamondD_Construct(engine::mapgenerator::MapGenDiamondD *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid);
void CC_THISCALL MapGenHook_MapGenDiamondD_PaintCell(engine::mapgenerator::MapGenDiamondD *self, int32_t x, int32_t y);

#endif
