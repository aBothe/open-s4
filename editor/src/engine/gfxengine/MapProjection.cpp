/*
 * MapProjection.cpp - see MapProjection.hpp.
 *
 * The x87 chains are inline asm with the original's instructions; fistp uses the control word of the thread, which
 * ClosestMapPoint sets to "chop" for its whole run (also for the calls it makes).
 */
#include "engine/gfxengine/MapProjection.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxMapCell.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

namespace {

inline uint32_t U(int32_t v) { return static_cast<uint32_t>(v); }
inline int32_t S(uint32_t v) { return static_cast<int32_t>(v); }
/* the width of 30 triangles in pixels: (width * 30) >> 16 (lea, lea, shl 1, sar 0x10) */
inline int32_t ThirtyWidths(int32_t width) { return S(U(width) * 30u) >> 16; }

/* the pixel lift of a cell's height as CellExtent computes it: fild, three fmul (view width, 1.65, 1/32), fistp qword,
 * then the low dword >> 16 */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// The height lift used by the cell code of 0x18C06760 and 0x18C05EC0 (ranges below). The port's inline asm (fildl,
// fistpll) mirrors the original's fild, fmul, fistp qword.
inline int32_t ExtentLift(uint8_t height)
{
    const int32_t value = height;
    int64_t lift;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k1]\n\t"
                     "fmuls  %[k2]\n\t"
                     "fmuls  %[k3]\n\t"
                     "fistpll %[lift]\n\t"
                     : [lift] "=m"(lift)
                     : [v] "m"(value), [k1] "m"(MapViewGeometry::ViewWidthFloat()),
                       [k2] "m"(MapViewGeometry::ScreenScaleFactor()),  /* 1.65 */
                       [k3] "m"(ThirtySecondScale())   /* 1/32 */
                     : "st", "memory");
    return S(static_cast<uint32_t>(lift)) >> 16;
}

} /* namespace */

int32_t MapProjection::ScreenOffsetStatus(int32_t x, int32_t y)
{
    if ((x | y) < 0)
        return 1;
    if (x >= MapViewGeometry::RenderWidth())
        return 1;
    if (y >= MapViewGeometry::RenderHeight())
        return 1;
    return 3;
}

uint8_t MapProjection::CellHeight(int32_t x, int32_t y)
{
    const uint32_t index = U(LayerMapSize()) * U(y) + U(x);
    return reinterpret_cast<const GfxMapCell *>(static_cast<uintptr_t>(LayerCells()))[index].height;
}

/* 0x18C06760 (cdecl, ret 0) */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Original 0x18C06760 changes no control word: its fistp uses whatever word is current (0x0C7F, or the chop that
// ClosestMapPoint sets).
// Original 0x18C06760-0x18C068BF, 121 instructions: range only, listing not repeated here.
void CC_CDECL MapProjection::ScreenOffsetOfCell(int32_t x, int32_t y, int32_t *offX, int32_t *offY)
{
    const uint32_t cellsAddress = LayerCells();
    if (cellsAddress == 0) {
        *offY = 0;
        *offX = 0;
        return;
    }
    const uint32_t top = (0u - U(MapViewGeometry::ViewHeight())) * 8u - (U(MapViewGeometry::ScrollFracY()) << 16);
    *offY = S(top);
    *offY = S((U(y) - U(MapViewGeometry::ScrollY()) + 7u) * U(MapViewGeometry::ViewHeight()) + top);

    const int32_t width = MapViewGeometry::ViewWidth();
    const uint32_t left = (U(MapViewGeometry::LeftGuiBorderWidth()) - U(ThirtyWidths(width)) - U(width >> 16)
                           - U(MapViewGeometry::ScrollFracX()))
                          << 16;
    int32_t odd;
    if (y & 1) {
        *offX = S(left);
        odd = 1;
    } else {
        *offX = S(left - U(width / 2));
        odd = 0;
    }
    const uint32_t column = U(x) - U(y / 2) - U(MapViewGeometry::ScrollX()) - U(odd) + 30u;
    *offX = S(U(*offX) + column * U(MapViewGeometry::ViewWidth()));

    /* a cell outside the map takes the height of cell 0 */
    const GfxMapCell *cell = reinterpret_cast<const GfxMapCell *>(static_cast<uintptr_t>(cellsAddress));
    const int32_t size = LayerMapSize();
    if ((x | y) >= 0 && x < size && y < size)
        cell += S(U(size) * U(y) + U(x));

    const int32_t heightValue = cell->height;
    const int32_t oldY = *offY;
    int64_t lift;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k1]\n\t"
                     "fmuls  %[k2]\n\t"
                     "fmuls  %[k3]\n\t"
                     "fistpll %[lift]\n\t"
                     : [lift] "=m"(lift)
                     : [v] "m"(heightValue), [k1] "m"(MapViewGeometry::ViewWidthFloat()),
                       [k2] "m"(MapViewGeometry::ScreenScaleFactor()),  /* 1.65 */
                       [k3] "m"(NegativeThirtySecond())   /* -1/32 */
                     : "st", "memory");
    *offY = S(U(oldY) + static_cast<uint32_t>(lift));
    *offX = *offX >> 16;
    *offY = *offY >> 16;
}

/* 0x18C064B0 (cdecl, ret 0) */
void CC_CDECL MapProjection::CellExtent(int32_t x, int32_t y, int32_t *offX, int32_t *offY, int32_t *above,
                                        int32_t *below)
{
    const uint32_t cellsAddress = LayerCells();
    if (cellsAddress == 0) {
        *offY = 0;
        *offX = 0;
        return;
    }
    const uint32_t top = (0u - U(MapViewGeometry::ViewHeight())) * 8u - (U(MapViewGeometry::ScrollFracY()) << 16);
    *offY = S(top);
    *offY = S((U(y) - U(MapViewGeometry::ScrollY()) + 7u) * U(MapViewGeometry::ViewHeight()) + top);

    const int32_t width = MapViewGeometry::ViewWidth();
    const uint32_t left = (U(MapViewGeometry::LeftGuiBorderWidth()) - U(ThirtyWidths(width)) - U(width >> 16)
                           - U(MapViewGeometry::ScrollFracX()))
                          << 16;
    int32_t odd;
    if (y & 1) {
        *offX = S(left);
        odd = 1;
    } else {
        *offX = S(left - U(width / 2));
        odd = 0;
    }
    const uint32_t column = U(x) - U(y / 2) - U(MapViewGeometry::ScrollX()) - U(odd) + 30u;
    *offX = S(U(*offX) + column * U(MapViewGeometry::ViewWidth()));

    /* a cell outside the map takes the heights around cell 0 */
    const GfxMapCell *cell = reinterpret_cast<const GfxMapCell *>(static_cast<uintptr_t>(cellsAddress));
    const int32_t size = LayerMapSize();
    if ((x | y) >= 0 && x < size && y < size)
        cell += S(U(size) * U(y) + U(x));

    const int32_t oldY = *offY;
    const int32_t own = ExtentLift(cell->height);
    *offY = S(U(oldY) - (U(own) << 16));
    *offX = *offX >> 16;
    *offY = *offY >> 16;

    /* above: the lower lift of the two cells of the row before */
    if (x > 0 && y > 0) {
        const int32_t rowSize = LayerMapSize();
        const int32_t straight = ExtentLift(cell[-rowSize].height);
        const int32_t diagonal = ExtentLift(cell[-rowSize - 1].height);
        const int32_t lower = straight < diagonal ? straight : diagonal;
        *above = S(U(MapViewGeometry::ViewHeight() >> 16) - U(own) + U(lower)) / 2;
    } else {
        *above = (MapViewGeometry::ViewHeight() >> 16) / 2;
    }

    /* below: the higher lift of the two cells of the next row */
    const int32_t rowSize = LayerMapSize();
    if (x < rowSize - 1 && y < rowSize - 1) {
        const int32_t diagonal = ExtentLift(cell[rowSize + 1].height);
        const int32_t straight = ExtentLift(cell[rowSize].height);
        const int32_t higher = diagonal > straight ? diagonal : straight;
        *below = S(U(MapViewGeometry::ViewHeight() >> 16) - U(own) + U(higher)) / 2;
    } else {
        *below = (MapViewGeometry::ViewHeight() >> 16) / 2;
    }
}

/* 0x18C05EC0 (cdecl, ret 0) */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under chop. The function sets _controlfp(0x300, 0x300) on entry and restores the old word
// before each return, so the conversion truncates. The DLL imports no _ftol (checked).
// Entry: _controlfp(0x300, 0x300) at 0x18C05EF9; restores at 0x18C06404, 0x18C06445 and 0x18C06478.
// Original 0x18C05EC0-0x18C0675D, 763 instructions: range only, listing not repeated here.
int32_t CC_CDECL MapProjection::ClosestMapPoint(int32_t x, int32_t y, int32_t *mapX, int32_t *mapY, int32_t outsideMap)
{
    if (LayerCells() == 0) {
        *mapY = 0;
        *mapX = 0;
        return -1;
    }
    const uint32_t oldControl = ControlFp(kRoundChop, kRoundingMask);

    /* the first guess, from the flat map */
    const int32_t width = MapViewGeometry::ViewWidth();
    const int32_t shiftedX = S(U(x) + U(width >> 17) + U(MapViewGeometry::ScrollFracX()));
    int32_t shiftedY = S(U(y) + U(MapViewGeometry::ViewHeight() >> 17) + U(MapViewGeometry::ScrollFracY()));
    if (MapViewGeometry::CameraMode() == 1)
        shiftedY = S(U(shiftedY) * 2u);
    const int32_t row = S(U(shiftedY / (width >> 16)) + U(MapViewGeometry::ScrollY()) + 1u);
    *mapY = row;

    uint32_t origin = U(MapViewGeometry::LeftGuiBorderWidth()) - U(ThirtyWidths(width));
    if (!(row & 1))
        origin -= U(width >> 17);
    origin -= U(width >> 16);
    origin -= U(MapViewGeometry::ScrollFracX());
    const int32_t column = S(U(shiftedX) - origin) / (width >> 16);
    const int32_t guessX = S(U(row / 2) + U(MapViewGeometry::ScrollX()) + U(column) - 30u);
    *mapX = guessX;

    if (guessX < 0 || *mapY < 0 || guessX >= LayerMapSize() || *mapY >= LayerMapSize()) {
        if (static_cast<uint8_t>(outsideMap) == 0) {
            *mapY = 0;
            *mapX = 0;
        }
        ControlFp(oldControl, kRoundingMask);
        return -1;
    }

    /* walk towards the position, at most 5 single steps (the two jumps are not counted, as in the original) */
    int32_t steps = 5;
    const float rowFactor = MapViewGeometry::CameraMode() != 0 ? 0.75f : 0.375f;
    const int32_t halfReach = (MapViewGeometry::ViewWidth() >> 16) / 2 + 1;
    for (;;) {
        int32_t cellX = 0;
        int32_t cellY = 0;
        int32_t above = 0;
        int32_t below = 0;
        CellExtent(*mapX, *mapY, &cellX, &cellY, &above, &below);

        const int32_t pixels = MapViewGeometry::ViewWidth() >> 16;
        const int32_t fromY = S(U(y) - U(cellY));
        int64_t product;
        /* fromY / (pixels * 1/32 * 1.65) */
        __asm__ volatile("fildl  %[w]\n\t"
                         "fildl  %[n]\n\t"
                         "fld    %%st(1)\n\t"
                         "fmuls  %[k1]\n\t"
                         "fmuls  %[k2]\n\t"
                         ".byte 0xDE, 0xF9\n\t" /* fdivp st(1), st: st(1) = st(1) / st(0), pop */
                         "fistpll %[p]\n\t"
                         "fstp   %%st(0)\n\t"
                         : [p] "=m"(product)
                         : [w] "m"(pixels), [n] "m"(fromY), [k1] "m"(ThirtySecondScale()),
                           [k2] "m"(MapViewGeometry::ScreenScaleFactor())
                         : "st", "st(1)", "st(2)", "memory");
        const int32_t rawRows = S(static_cast<uint32_t>(product));
        const int32_t rows = rawRows / 7; /* imul 0x92492493; add edx; sar 2; add the sign */
        __asm__ volatile("fildl  %[v]\n\t"
                         "fmuls  %[k]\n\t"
                         "fistpll %[p]\n\t"
                         : [p] "=m"(product)
                         : [v] "m"(rows), [k] "m"(rowFactor)
                         : "st", "memory");
        const int32_t stepRows = S(static_cast<uint32_t>(product));
        const int32_t fromX = S(U(x) - U(cellX));
        const float half = HalfConstant(); /* 0.5 */
        if (fromX < 0) {
            __asm__ volatile("fildl  %[w]\n\t"
                             "fildl  %[n]\n\t"
                             ".byte 0xD8, 0xF1\n\t" /* fdiv st, st(1) */
                             "fsubs  %[h]\n\t"
                             "fistpll %[p]\n\t"
                             "fstp   %%st(0)\n\t"
                             : [p] "=m"(product)
                             : [w] "m"(pixels), [n] "m"(fromX), [h] "m"(half)
                             : "st", "st(1)", "memory");
        } else {
            __asm__ volatile("fildl  %[w]\n\t"
                             "fildl  %[n]\n\t"
                             ".byte 0xD8, 0xF1\n\t" /* fdiv st, st(1) */
                             "fadds  %[h]\n\t"
                             "fistpll %[p]\n\t"
                             "fstp   %%st(0)\n\t"
                             : [p] "=m"(product)
                             : [w] "m"(pixels), [n] "m"(fromX), [h] "m"(half)
                             : "st", "st(1)", "memory");
        }
        const int32_t stepColumns = S(static_cast<uint32_t>(product));

        bool done = true;
        const int32_t absRows = stepRows < 0 ? S(0u - U(stepRows)) : stepRows;
        if (absRows > 0 && (y < S(U(cellY) - U(above)) || y >= S(U(cellY) + U(below)))) {
            *mapY = S(U(*mapY) + U(stepRows));
            *mapX = S(U(*mapX) + U(stepRows / 2));
            done = false;
        } else if (stepRows <= 1 && stepColumns != 0
                   && (x < S(U(cellX) - U(halfReach)) || x >= S(U(cellX) + U(halfReach)))) {
            *mapX = S(U(*mapX) + U(stepColumns));
            done = false;
        } else if (y < S(U(cellY) - U(above)) || y > S(U(cellY) + U(below))) {
            if (--steps >= 0) {
                const int32_t step = absRows < 1 ? (rawRows >= 0 ? 1 : -1) : stepRows;
                *mapY = S(U(*mapY) + U(step));
                done = false;
            }
        }

        const int32_t nowX = *mapX;
        const int32_t nowY = *mapY;
        if ((nowX | nowY) < 0 || nowX >= LayerMapSize() || nowY >= LayerMapSize()) {
            GFX_TRACE("GFX ENGINE: Error while calculating coordinates!"); /* "GFX ENGINE: Error while calculating coordinates!" */
            *mapY = 0;
            *mapX = 0;
            ControlFp(oldControl, kRoundingMask);
            return -1;
        }
        if (done || steps < 0)
            break;
    }

    /* take the closest of the cell and six neighbours */
    int32_t distance[7];
    for (int32_t i = 1; i < 7; ++i)
        distance[i] = kNoDistance;
    int32_t offX = 0;
    int32_t offY = 0;
    ScreenOffsetOfCellAtEntry(*mapX, *mapY, &offX, &offY);
    distance[0] = SquaredDistance(offX, offY, x, y);
    if (*mapX > 0) {
        ScreenOffsetOfCellAtEntry(*mapX - 1, *mapY, &offX, &offY);
        distance[1] = SquaredDistance(offX, offY, x, y);
    }
    if (*mapX < LayerMapSize() - 1) {
        ScreenOffsetOfCellAtEntry(*mapX + 1, *mapY, &offX, &offY);
        distance[2] = SquaredDistance(offX, offY, x, y);
    }
    if (*mapY > 0) {
        ScreenOffsetOfCellAtEntry(*mapX, *mapY - 1, &offX, &offY);
        distance[3] = SquaredDistance(offX, offY, x, y);
    }
    if (*mapY > 0 && *mapX > 0) {
        ScreenOffsetOfCellAtEntry(*mapX - 1, *mapY - 1, &offX, &offY);
        distance[4] = SquaredDistance(offX, offY, x, y);
    }
    if (*mapY < LayerMapSize() - 1 && *mapX < LayerMapSize() - 1) {
        ScreenOffsetOfCellAtEntry(*mapX + 1, *mapY + 1, &offX, &offY);
        distance[5] = SquaredDistance(offX, offY, x, y);
    }
    if (*mapY < LayerMapSize() - 1) {
        ScreenOffsetOfCellAtEntry(*mapX, *mapY + 1, &offX, &offY);
        distance[6] = SquaredDistance(offX, offY, x, y);
    }

    int32_t best = 0;
    int32_t bestDistance = kNoDistance;
    for (int32_t i = 0; i < 7; ++i) {
        if (distance[i] < bestDistance) {
            bestDistance = distance[i];
            best = i;
        }
    }
    switch (best) { /* jump table 0x18C0648C */
    case 1: --*mapX; break;
    case 2: ++*mapX; break;
    case 3: --*mapY; break;
    case 4: --*mapY; --*mapX; break;
    case 5: ++*mapY; ++*mapX; break;
    case 6: ++*mapY; break;
    default: break;
    }
    ControlFp(oldControl, kRoundingMask);
    return S(U(*mapY) * U(LayerMapSize()) + U(*mapX));
}

/* 0x18C068F0 (rebuilt): the squared distance; the products wrap at 32 bits as the imul of the original does */
int32_t CC_CDECL S4R_MapProjection_SquaredDistance(int32_t ax, int32_t ay, int32_t bx, int32_t by)
{
    const uint32_t dx = uint32_t(bx) - uint32_t(ax);
    const uint32_t dy = uint32_t(by) - uint32_t(ay);
    return int32_t(dy * dy + dx * dx);
}

} /* namespace engine::gfxengine */
