/*
 * MapGenDiamondF.cpp - the constructor (0x1A802F60) and the slot-1 routine (0x1A803120) of MapGenDiamondF.
 */
#include "engine/mapgenerator/MapGenDiamondF.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"

namespace engine {
namespace mapgenerator {

namespace {
/* the constant at 0x1A8080A0 (20.0f, the word before the 0x1A8080A4 table) */
const float kTwenty = 20.0f;
} /* namespace */

/* 0x1A802F60 (thiscall, ret 0x24): the base gets (a1, a2, a3, a4, a6, a7, a8, a9) (the listing pushes them in that order);
 * after the call: dl = byte a5 -> [+0x3C]; vtable 0x1A8080A4; half = (W + H) / 2 -> [+0x2C]; fild half; fdivr 20.0f;
 * [+0x30] = X0 + W/2; [+0x34] = Y0 + H/2; fstp dword [+0x38]. */
MapGenDiamondF *MapGenDiamondF::Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5,
                                          int32_t a6, int32_t a7, int32_t a8, WordGrid *a9)
{
    MapGenDiamond::Construct(a1, a2, a3, a4, a6, a7, a8, a9);
    Flag = static_cast<uint8_t>(a5);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080A4u));

    const int32_t w = X1 - X0;
    const int32_t h = Y1 - Y0;
    HalfSum = (w + h) / 2;

    float ratio = 0.0f;
    const int32_t half = HalfSum;
    __asm__ volatile(
        "fildl   %[half]\n\t"
        "fdivrs  %[twenty]\n\t"
        "fstps   %[out]\n\t"
        : [out] "=m"(ratio)
        : [half] "m"(half), [twenty] "m"(kTwenty)
        : "memory");
    Ratio = ratio;

    MidX = X0 + w / 2;
    MidY = Y0 + h / 2;
    return this;
}

/* 0x1A803120 (thiscall, ret 8): Set (MarkCell) at (x, y); cell = cells[y * Side + x];
 *   if ((int)cell.Kind != RectWidth) cell.Kind = (byte)RectWidth; cell.Value++ (byte) */
void MapGenDiamondF::Stamp(int32_t x, int32_t y)
{
    MarkCell(x, y);
    MapGenCellMap::Cell *cell = &MapGenCellMap::Cells()[y * Side + x];
    if (static_cast<int32_t>(cell->Kind) != RectWidth)
        cell->Kind = static_cast<uint8_t>(RectWidth);
    cell = &MapGenCellMap::Cells()[y * Side + x];
    cell->Value = static_cast<uint8_t>(cell->Value + 1);
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenDiamondF *CC_THISCALL MapGenHook_MapGenDiamondF_Construct(engine::mapgenerator::MapGenDiamondF *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7, int32_t a8, engine::mapgenerator::WordGrid *a9)
{
    return self->Construct(a1, a2, a3, a4, a5, a6, a7, a8, a9);
}

void CC_THISCALL MapGenHook_MapGenDiamondF_Stamp(engine::mapgenerator::MapGenDiamondF *self, int32_t x, int32_t y)
{
    self->Stamp(x, y);
}
