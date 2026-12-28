/*
 * MapGenDiamondD.cpp - the constructor of MapGenDiamondD (0x1A806AD0).
 */
#include "engine/mapgenerator/MapGenDiamondD.hpp"

namespace engine {
namespace mapgenerator {

namespace {
/* the constant at 0x1A8080F4 (12.0f, the word right after the 0x1A8080D8 table) */
const float kTwelve = 12.0f;
} /* namespace */

/* 0x1A806AD0 (thiscall, ret 0x20):
 *   call 0x1A801630 (all eight arguments in order); vtable = 0x1A8080F8;
 *   ebp = [+0x18] (X1), ebx = [+0x14] (Y0), ecx = [+0x1C] - ebx (H), edi = [+0x10] (X0);
 *   half = (X1 - X0 + H) / 2 -> [+0x2C] and kept on the x87 stack (fild);
 *   fdivr dword [0x1A8080F4] (12.0f / half); [+0x30] = X0 + (X1 - X0)/2; [+0x34] = Y0 + H/2; fstp dword [+0x38]
 * The x87 divide and the store are inline (the original's rounding of the quotient to single precision). */
MapGenDiamondD *MapGenDiamondD::Construct(int32_t left, int32_t top, int32_t right, int32_t bottom,
                                          int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid)
{
    MapGenDiamond::Construct(left, top, right, bottom, paintValue, margin, side, grid);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080F8u));

    const int32_t width = X1 - X0;
    const int32_t height = Y1 - Y0;
    HalfSum = (width + height) / 2;

    float ratio = 0.0f;
    const int32_t half = HalfSum;
    __asm__ volatile(
        "fildl   %[half]\n\t"
        "fdivrs  %[twelve]\n\t"
        "fstps   %[out]\n\t"
        : [out] "=m"(ratio)
        : [half] "m"(half), [twelve] "m"(kTwelve)
        : "memory");
    Ratio = ratio;

    MidX = X0 + width / 2;
    MidY = Y0 + height / 2;
    return this;
}

/* 0x1A806B60 (thiscall, ret 8):
 *   edi = y; ebx = x; call 0x1A801D10 (Set on [+0x20] at (x - [+0x24], y - [+0x28]), v = 1);
 *   edx = [+0xC] * y + x; ecx = [0x1A809074]; word[edx] = low word of [+4] */
void MapGenDiamondD::PaintCell(int32_t x, int32_t y)
{
    MarkCell(x, y);
    Words()[y * Side + x] = static_cast<uint16_t>(PaintValue);
}

uint16_t *MapGenDiamondD::Words()
{
    return *reinterpret_cast<uint16_t **>(static_cast<uintptr_t>(0x1A809074u));
}

} /* namespace mapgenerator */
} /* namespace engine */

void CC_THISCALL MapGenHook_MapGenDiamondD_PaintCell(engine::mapgenerator::MapGenDiamondD *self, int32_t x, int32_t y)
{
    self->PaintCell(x, y);
}

engine::mapgenerator::MapGenDiamondD *CC_THISCALL MapGenHook_MapGenDiamondD_Construct(engine::mapgenerator::MapGenDiamondD *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid)
{
    return self->Construct(left, top, right, bottom, paintValue, margin, side, grid);
}
