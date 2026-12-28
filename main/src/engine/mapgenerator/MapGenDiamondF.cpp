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

int32_t AbsOf(int32_t value)
{
    return value < 0 ? -value : value;
}
} /* namespace */

/* 0x1A802F60 (thiscall, ret 0x24): the base gets (left, top, right, bottom, paintValue, margin, side, grid) (the listing pushes them in that order);
 * after the call: dl = byte flag -> [+0x3C]; vtable 0x1A8080A4; half = (W + H) / 2 -> [+0x2C]; fild half; fdivr 20.0f;
 * [+0x30] = X0 + W/2; [+0x34] = Y0 + H/2; fstp dword [+0x38]. */
MapGenDiamondF *MapGenDiamondF::Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t flag,
                                          int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid)
{
    MapGenDiamond::Construct(left, top, right, bottom, paintValue, margin, side, grid);
    Flag = static_cast<uint8_t>(flag);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080A4u));

    const int32_t width = X1 - X0;
    const int32_t height = Y1 - Y0;
    HalfSum = (width + height) / 2;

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

    MidX = X0 + width / 2;
    MidY = Y0 + height / 2;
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
 *   random: seed = Next() (count++, seed = seed * 0x6C078965 + 1); remainder = (seed >> 16) % 3 (unsigned div)
 *           st0 = distance * Ratio; fsubr 20.0f (20 - distance * Ratio); fiadd remainder; fiadd cell.Value; call _ftol; cell.Value = al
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

    const int32_t distance = AbsOf(x - MidX) + AbsOf(y - MidY);

    double product = 0.0;
    __asm__ volatile(
        "fildl   %[d]\n\t"
        "fmuls   %[ratio]\n\t"
        "fstpl   %[out]\n\t"
        : [out] "=m"(product)
        : [d] "m"(distance), [ratio] "m"(Ratio)
        : "memory");

    if (!(product < static_cast<double>(kTwenty))) {
        cells[centre].Value = static_cast<uint8_t>(cells[centre].Value + 1);
        return;
    }

    const uint32_t seed = MapGenLcg::Current()->Next();
    const int32_t remainder = static_cast<int32_t>((seed >> 16) % 3u);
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
        : [d] "m"(distance), [ratio] "m"(Ratio), [twenty] "m"(kTwenty), [rem] "m"(remainder), [value] "m"(value)
        : "memory");

    cells[centre].Value = static_cast<uint8_t>(static_cast<int32_t>(result));
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenDiamondF *CC_THISCALL MapGenHook_MapGenDiamondF_Construct(engine::mapgenerator::MapGenDiamondF *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t flag, int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid)
{
    return self->Construct(left, top, right, bottom, flag, paintValue, margin, side, grid);
}

void CC_THISCALL MapGenHook_MapGenDiamondF_Stamp(engine::mapgenerator::MapGenDiamondF *self, int32_t x, int32_t y)
{
    self->Stamp(x, y);
}

void CC_THISCALL MapGenHook_MapGenDiamondF_ShadeCell(engine::mapgenerator::MapGenDiamondF *self, int32_t x, int32_t y)
{
    self->ShadeCell(x, y);
}
