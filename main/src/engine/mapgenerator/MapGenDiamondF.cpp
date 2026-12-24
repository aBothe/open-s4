/*
 * MapGenDiamondF.cpp - the constructor (0x1A802F60) and the slot-1 routine (0x1A803120) of MapGenDiamondF.
 */
#include "engine/mapgenerator/MapGenDiamondF.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"
#include "engine/mapgenerator/MapGenLcg.hpp"

namespace engine {
namespace mapgenerator {

namespace {
/* the constant at 0x1A8080A0 (20.0f, the word before the 0x1A8080A4 table) */
const float kTwenty = 20.0f;

int32_t AbsOf(int32_t v)
{
    return v < 0 ? -v : v;
}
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
 *   if ((int)cell.Kind != PaintValue) cell.Kind = (byte)PaintValue; cell.Value++ (byte) */
void MapGenDiamondF::Stamp(int32_t x, int32_t y)
{
    MarkCell(x, y);
    MapGenCellMap::Cell *cell = &MapGenCellMap::Cells()[y * Side + x];
    if (static_cast<int32_t>(cell->Kind) != PaintValue)
        cell->Kind = static_cast<engine::CellKind>(PaintValue);
    cell = &MapGenCellMap::Cells()[y * Side + x];
    cell->Value = static_cast<uint8_t>(cell->Value + 1);
}

/* 0x1A803000 (thiscall, ret 8). Listing (porter/dis4.txt, abridged):
 *   push 1; Set(ecx = x - [+0x24], eax = y - [+0x28], 1) via [+0x20]
 *   if ([+0x3C] == 0) exit
 *   d = |x - [+0x30]| + |y - [+0x34]|
 *   fild d; fld st0; fmul dword [+0x38]; fcomp dword [0x1A8080A0 = 20.0f]
 *   if (st0 >= 20.0f): cell.Value++ (inc cl) and exit
 *   random: seed = Next() (count++, seed = seed * 0x6C078965 + 1); rem = (seed >> 16) % 3 (unsigned div)
 *           st0 = d * Ratio; fsubr 20.0f (20 - d * Ratio); fiadd rem; fiadd cell.Value; call _ftol; cell.Value = al
 * The float work is inline x87 (the product is kept at double precision, as the 53-bit control word keeps it). */
void MapGenDiamondF::ShadeCell(int32_t x, int32_t y)
{
    Grid->Set(x - OriginX, y - OriginY, 1);
    MapGenCellMap::Cell *cells = MapGenCellMap::Cells();
    const int32_t centre = Side * y + x;

    /* 0x1A80302A..0x1A803048: before the Flag test the cell's kind (byte +1) becomes PaintValue when it differs.
     * The port lacked this store; it changes the cell arrays (the preview is not affected). */
    if (static_cast<int32_t>(cells[centre].Kind) != PaintValue)
        cells[centre].Kind = static_cast<engine::CellKind>(PaintValue);

    if (Flag == 0)
        return;

    const int32_t d = AbsOf(x - MidX) + AbsOf(y - MidY);

    double product = 0.0;
    __asm__ volatile(
        "fildl   %[d]\n\t"
        "fmuls   %[ratio]\n\t"
        "fstpl   %[out]\n\t"
        : [out] "=m"(product)
        : [d] "m"(d), [ratio] "m"(Ratio)
        : "memory");

    if (!(product < static_cast<double>(kTwenty))) {
        cells[centre].Value = static_cast<uint8_t>(cells[centre].Value + 1);
        return;
    }

    const uint32_t seed = MapGenLcg::Current()->Next();
    const int32_t rem = static_cast<int32_t>((seed >> 16) % 3u);
    const int32_t value = cells[centre].Value;

    double result = 0.0;
    __asm__ volatile(
        "fildl   %[d]\n\t"
        "fmuls   %[ratio]\n\t"
        "fsubrs  %[twenty]\n\t"
        "fiaddl  %[rem]\n\t"
        "fiaddl  %[value]\n\t"
        "fstpl   %[out]\n\t"
        : [out] "=m"(result)
        : [d] "m"(d), [ratio] "m"(Ratio), [twenty] "m"(kTwenty), [rem] "m"(rem), [value] "m"(value)
        : "memory");

    cells[centre].Value = static_cast<uint8_t>(static_cast<int32_t>(result));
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

void CC_THISCALL MapGenHook_MapGenDiamondF_ShadeCell(engine::mapgenerator::MapGenDiamondF *self, int32_t x, int32_t y)
{
    self->ShadeCell(x, y);
}
