/*
 * CellField.cpp - engine::mapgenerator::CellField constructor (0x1A801000).
 */
#include "engine/mapgenerator/CellField.hpp"
#include "engine/mapgenerator/MapGenAllocator.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"

#define MAPGEN_VT_CELLFIELD 0x1A80805Cu /* CellField vtable in .rdata */

#define MAPGEN_X87_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

namespace {

/* |v| as the original's sign trick computes it ((v ^ s) - s with s = v >> 31) */
int32_t Abs32(int32_t v)
{
    const int32_t s = v >> 31;
    return static_cast<int32_t>((static_cast<uint32_t>(v) ^ static_cast<uint32_t>(s)) - static_cast<uint32_t>(s));
}

} /* namespace */

namespace engine {
namespace mapgenerator {

/* 0x1A801000: mov eax,[esp+4]; push esi; mov esi,ecx; push eax; lea ecx,[esi+4]; call 0x1A802A40 (MapGenGrid::Allocate);
 * mov ecx,[esp+0xC]; mov [esi],0x1A80805C; mov [esi+0xC],ecx; mov eax,esi; pop esi; ret 8 */
CellField *CellField::Construct(int size, int extent)
{
    Grid.Allocate(size);
    Extent  = extent;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(MAPGEN_VT_CELLFIELD));
    return this;
}

/* ---- the DLL's import slots and the x87 steps (inline, as the original runs them; _ftol and _CIpow of MapGenerator.dll) ---- */

void *&CellField::FtolSlot() { return *reinterpret_cast<void **>(static_cast<uintptr_t>(0x1A808004u)); }
void *&CellField::PowSlot() { return *reinterpret_cast<void **>(static_cast<uintptr_t>(0x1A808008u)); }

/* one LCG draw: calls++; state = state * 0x6C078965 + 1; the high word of the new state modulo divisor */
uint32_t CellField::NextDraw(uint32_t divisor)
{
    TerrainPasses::RandomState *random = TerrainPasses::Random();
    random->Calls = random->Calls + 1u;
    const uint32_t state = random->State * 0x6C078965u + 1u;
    random->State = state;
    return (state >> 16) % divisor;
}

/* 0x1A801030, the steps "fild [a]; fadd qword [p]; call _ftol" */
int32_t CellField::TruncSum(int32_t a, double p)
{
    int32_t result;
    __asm__ volatile("fildl  %[a]\n\t"
                     "faddl  %[p]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [a] "m"(a), [p] "m"(p), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A801030, the steps "fild [a]; fmul qword [0x1A808068]; call _ftol" */
int32_t CellField::TruncScaled(int32_t a)
{
    int32_t result;
    __asm__ volatile("fildl  %[a]\n\t"
                     "fmull  %[k]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [a] "m"(a), [k] "m"(ThresholdFactor()), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A801030, the steps "fild [n]; fld qword [0x1A808070]; call _CIpow; call _ftol" (pow(n, 3.0) truncated) */
int32_t CellField::TruncPow(int32_t n)
{
    int32_t result;
    __asm__ volatile("fildl  %[n]\n\t"
                     "fldl   %[c]\n\t"
                     "calll  *%[pow]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [n] "m"(n), [c] "m"(DistanceExponent()), [pow] "m"(PowSlot()), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A801030, the steps "fild [side]; fld qword [0x1A808070]; call _CIpow; fstp qword [p]" */
double CellField::PowDouble(int32_t n)
{
    double result;
    __asm__ volatile("fildl  %[n]\n\t"
                     "fldl   %[c]\n\t"
                     "calll  *%[pow]\n\t"
                     "fstpl  %[result]\n\t"
                     : [result] "=m"(result)
                     : [n] "m"(n), [c] "m"(DistanceExponent()), [pow] "m"(PowSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A801030, the steps "fild [extent]; fmul dword [0x1A808060]; fimul [sq]; fisub [n]; call _ftol" */
int32_t CellField::TruncCount(int32_t extent, int32_t sq, int32_t n)
{
    int32_t result;
    __asm__ volatile("fildl  %[e]\n\t"
                     "fmuls  %[f]\n\t"
                     "fimull %[sq]\n\t"
                     "fisubl %[n]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [e] "m"(extent), [f] "m"(CountFactor()), [sq] "m"(sq), [n] "m"(n), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A801DC0 (the scaled count of the trace pass): fild value; fmul dword factor; call _ftol */
int32_t CellField::TruncScaledInt(int32_t value, float factor)
{
    int32_t result;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[f]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [v] "m"(value), [f] "m"(factor), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A806380 and 0x1A8060A0, the steps "fild [extent]; fmul dword [0x1A808060]; fimul [sq]; fisub [n]; fmul dword [scale]; call _ftol" */
int32_t CellField::TruncCountScaled(int32_t extent, int32_t sq, int32_t n, float scale)
{
    int32_t result;
    __asm__ volatile("fildl  %[e]\n\t"
                     "fmuls  %[f]\n\t"
                     "fimull %[sq]\n\t"
                     "fisubl %[n]\n\t"
                     "fmuls  %[s]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [e] "m"(extent), [f] "m"(CountFactor()), [sq] "m"(sq), [n] "m"(n), [s] "m"(scale), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A806380 (thiscall, ret 0xC, 580 bytes). Mode = byte 0x1A809054, side = Grid.side, flag = the third argument.
 *   mode bit0 only (P1): flag != 0: first = r1 = draw % side; second = r1 + draw % (side - r1)
 *                        flag == 0: first = r1 = draw % (side - 1); second = r1 + 1 + draw % (side - r1 - 1)
 *   mode bit1 only (P2): flag != 0: first = draw % side; second = draw % (side - first)
 *                        flag == 0: first = draw % (side - 1); second = draw % (side - first - 1)
 *   both bits (P3):      flag != 0: first = draw % (side >> 1); second = first + draw % (side - 2 * first)
 *                        flag == 0: first = draw % ((side - 1) >> 1); second = first + 1 + draw % (side - 2 * first - 2)
 *   (the divisors use the sign-adjusted halves of the listing: (x - (x >> 31)) >> 1 for x = side and x = side - 1) */
void CellField::PickPair(int32_t *first, int32_t *second, uint8_t flag)
{
    const uint8_t mode = PickMode();
    const int32_t side = Grid.side;
    const bool bit0 = (mode & 1u) != 0u;
    const bool bit1 = (mode & 2u) != 0u;

    if (bit0 && !bit1) {
        if (flag != 0u) {
            const int32_t r1 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side)));
            *first = r1;
            const int32_t r2 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - r1)));
            *second = r2 + r1;
        } else {
            const int32_t r1 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - 1)));
            *first = r1;
            const int32_t r2 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - r1 - 1)));
            *second = r2 + r1 + 1;
        }
    } else if (!bit0 && bit1) {
        if (flag != 0u) {
            const int32_t r1 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side)));
            *first = r1;
            *second = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - r1)));
        } else {
            const int32_t r1 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - 1)));
            *first = r1;
            *second = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - r1 - 1)));
        }
    } else if (bit0 && bit1) {
        if (flag != 0u) {
            const int32_t half = (side - (side >> 31)) >> 1;
            const int32_t r1 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(half)));
            *first = r1;
            const int32_t r2 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - r1 - r1)));
            *second = r2 + r1;
        } else {
            const int32_t sideMinusOne = side - 1;
            const int32_t half = (sideMinusOne - (sideMinusOne >> 31)) >> 1;
            const int32_t r1 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(half)));
            *first = r1;
            const int32_t r2 = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side - r1 - r1 - 2)));
            *second = r2 + r1 + 1;
        }
    }
}

/* 0x1A801030 (thiscall, ret 0, 1513 bytes; vtable slot 0). Listing frame: A = the column weights (new side*4, zeroed), B = the
 * row weights (new side*4, zeroed), i = the point index (from 1), x and y = the current point, minX/minY = the argmins,
 * refinedX/refinedY, bestD = the best refined distance (not reset between the X and the Y search). */
void CellField::PlacePoints()
{
    const int32_t side = Grid.side;
    uint8_t *cells = Grid.cells;

    /* point 0: two draws, the first is x and the second is y */
    int32_t x = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side)));
    int32_t y = static_cast<int32_t>(NextDraw(static_cast<uint32_t>(side)));
    cells[y * side + x] = 0x65;
    PointList()[0]->SetFirst(x, y);

    int32_t *a = static_cast<int32_t *>(MapGenAllocator::Allocate(static_cast<unsigned>(side) * 4u));
    __builtin_memset(a, 0, static_cast<size_t>(side) * 4u);
    int32_t *b = static_cast<int32_t *>(MapGenAllocator::Allocate(static_cast<unsigned>(side) * 4u));
    __builtin_memset(b, 0, static_cast<size_t>(side) * 4u);

    if (PointCount() > 1) {
        const double p = PowDouble(side);
        for (int32_t i = 1; i < static_cast<int32_t>(PointCount()); ++i) {
            /* the current point gets the base weight, then every row and column at distance k gets the curve value */
            a[x] = TruncSum(a[x], p);
            b[y] = TruncSum(b[y], p);
            for (int32_t k = 1; k < side; ++k) {
                const int32_t v = TruncPow(side - k);
                if (x - k >= 0) {
                    a[x - k] += v;
                }
                if (x + k < side) {
                    a[x + k] += v;
                }
                if (y - k >= 0) {
                    b[y - k] += v;
                }
                if (y + k < side) {
                    b[y + k] += v;
                }
            }

            /* the argmin of A and of B (strict, the first index wins; the search starts at index 1 with index 0 as the first best) */
            int32_t minX = 0;
            int32_t minY = 0;
            for (int32_t j = 1; j < side; ++j) {
                if (a[minX] > a[j]) {
                    minX = j;
                }
                if (b[minY] > b[j]) {
                    minY = j;
                }
            }
            PointList()[i]->SetFirst(minX, minY);

            const int32_t thresholdX = TruncScaled(a[minX]);
            const int32_t thresholdY = TruncScaled(b[minY]);
            int32_t bestD = 0;

            /* X refinement: a column cx other than minX whose weight is above minX's (plus its threshold) and whose distances to the
             * earlier points are larger than the current ones */
            int32_t refinedX = minX;
            for (int32_t cx = 0; cx < side; ++cx) {
                if (cx == minX) {
                    continue;
                }
                if (a[minX] + thresholdX <= a[cx]) {
                    continue;
                }
                int32_t d0 = side + side;
                int32_t d1 = side + side;
                for (int32_t j = 0; j < i; ++j) {
                    int32_t xj = 0;
                    int32_t yj = 0;
                    PointList()[j]->GetFirst(&xj, &yj);
                    const int32_t dist0 = Abs32(yj - minY) + Abs32(xj - minX);
                    if (dist0 < d0) {
                        d0 = dist0;
                    }
                    const int32_t dist1 = Abs32(xj - cx) + Abs32(yj - minY);
                    if (dist1 < d1) {
                        d1 = dist1;
                    }
                }
                if (d1 > d0 && d1 > bestD) {
                    refinedX = cx;
                    bestD = d1;
                }
            }

            /* Y refinement, with the refined x */
            int32_t refinedY = minY;
            for (int32_t cy = 0; cy < side; ++cy) {
                if (cy == minY) {
                    continue;
                }
                if (b[minY] + thresholdY <= b[cy]) {
                    continue;
                }
                int32_t d0 = side + side;
                int32_t d1 = side + side;
                for (int32_t j = 0; j < i; ++j) {
                    int32_t xj = 0;
                    int32_t yj = 0;
                    PointList()[j]->GetFirst(&xj, &yj);
                    const int32_t dist0 = Abs32(xj - refinedX) + Abs32(yj - minY);
                    if (dist0 < d0) {
                        d0 = dist0;
                    }
                    const int32_t dist1 = Abs32(yj - cy) + Abs32(xj - refinedX);
                    if (dist1 < d1) {
                        d1 = dist1;
                    }
                }
                if (d1 > d0 && d1 > bestD) {
                    refinedY = cy;
                    bestD = d1;
                }
            }

            x = refinedX;
            y = refinedY;
            cells[y * side + x] = 0x65;
            PointList()[i]->SetFirst(x, y);
        }
    }

    MapGenAllocator::Free(a);
    MapGenAllocator::Free(b);

    /* the extra cells: count = ftol(Extent * 0.01f * side * side - count0), each set from a random start that is free */
    const int32_t sideSquared = side * side;
    int32_t remaining = TruncCount(Extent, sideSquared, static_cast<int32_t>(PointCount()));
    for (; remaining > 0; --remaining) {
        uint32_t index = NextDraw(static_cast<uint32_t>(sideSquared));
        while (cells[index] != 0) {
            index = (static_cast<int32_t>(index + 1) < sideSquared) ? index + 1 : 0;
        }
        cells[index] = 1;
    }
}

} // namespace mapgenerator
} // namespace engine

engine::mapgenerator::CellField *CC_THISCALL MapGenHook_CellField_Construct(engine::mapgenerator::CellField *self, int size, int extent)
{
    return self->Construct(size, extent);
}

void CC_THISCALL MapGenHook_CellField_PlacePoints(engine::mapgenerator::CellField *self)
{
    self->PlacePoints();
}

void CC_THISCALL MapGenHook_CellField_PickPair(engine::mapgenerator::CellField *self, int32_t *first, int32_t *second, uint8_t flag)
{
    self->PickPair(first, second, flag);
}
