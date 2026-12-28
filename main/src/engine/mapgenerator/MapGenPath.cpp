/*
 * MapGenPath.cpp - the segment walk, the trace and the neighbour count of MapGenerator.dll (see MapGenPath.hpp).
 *
 * The float steps are the original's x87 instructions, inlined: the squared distances call _CIpow with the exponent 2.0 and the
 * truncation is _ftol, both through the DLL's own import slots, so the values round exactly as the original's.
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenPath.hpp"
#include "engine/mapgenerator/MapGenRandomSource.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"

#define MAPGEN_X87_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory"

namespace {

const double kTwo = 2.0;     /* 0x1A808110 */
const double kQuarter = 0.25; /* 0x1A808108 */
const float kHalf = 0.5f;     /* 0x1A80808C */

} /* namespace */

namespace engine {
namespace mapgenerator {

/* ---- the DLL's import slots (the thunks jump through them): _ftol and _CIpow ---- */

void *&MapGenPath::FtolSlot() { return *reinterpret_cast<void **>(0x1A808004u); }
void *&MapGenPath::PowSlot() { return *reinterpret_cast<void **>(0x1A808008u); }

/* ---- random ---- */

/* the draw of the generator state at 0x1A80907C (the first draw of 0x1A8071A8 and the state step of 0x1A807251):
 *   calls++; state = state * 0x6C078965 + 1 */
uint32_t MapGenPath::StepState()
{
    TerrainPasses::RandomState *random = TerrainPasses::Random();
    random->Calls += 1;
    random->State = random->State * 0x6C078965u + 1u;
    return random->State;
}

/* 0x1A807251: the state step, then (state >> 16) % divisor (the byte at 0x1A809030) */
uint32_t MapGenPath::DrawRemainder()
{
    const uint32_t state = StepState();
    return (state >> 16) % static_cast<uint32_t>(Divisor());
}

/* ---- x87 helpers ---- */

/* 0x1A8071A8 .. 0x1A807203 use: fild a; fld 2.0; call _CIpow; fild b; fld 2.0; call _CIpow; faddp; fsqrt; call _ftol */
int32_t MapGenPath::SquaredDistance(int32_t first, int32_t second)
{
    int32_t result;
    __asm__ volatile("fildl  %[a]\n\t"
                     "fldl   %[two]\n\t"
                     "calll  *%[pow]\n\t"
                     "fildl  %[b]\n\t"
                     "fldl   %[two]\n\t"
                     "calll  *%[pow]\n\t"
                     "faddp  %%st, %%st(1)\n\t"
                     "fsqrt\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [a] "m"(first), [b] "m"(second), [two] "m"(kTwo), [pow] "m"(PowSlot()), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* 0x1A807080 (the first distance): the same, then fmul 0.25 before _ftol */
int32_t MapGenPath::QuarterDistance(int32_t first, int32_t second)
{
    int32_t result;
    __asm__ volatile("fildl  %[a]\n\t"
                     "fldl   %[two]\n\t"
                     "calll  *%[pow]\n\t"
                     "fildl  %[b]\n\t"
                     "fldl   %[two]\n\t"
                     "calll  *%[pow]\n\t"
                     "faddp  %%st, %%st(1)\n\t"
                     "fsqrt\n\t"
                     "fmull  %[quarter]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [a] "m"(first), [b] "m"(second), [two] "m"(kTwo), [quarter] "m"(kQuarter), [pow] "m"(PowSlot()),
                       [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* base + k*slope + 0.5f, truncated. The original subtracts k*slope where it uses base - k*slope; the caller passes -k there,
 * which gives the same value exactly (x + (-y) == x - y), so no subtraction instruction is needed. */
int32_t MapGenPath::RoundCoordinate(const Ext80 &slope, int32_t base, int32_t k)
{
    int32_t result;
    __asm__ volatile("fildl  %[k]\n\t"
                     "fldt   (%[slope])\n\t"
                     "fmulp  %%st, %%st(1)\n\t"
                     "fildl  %[base]\n\t"
                     "faddp  %%st, %%st(1)\n\t"
                     "fadds  %[half]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [k] "m"(k), [base] "m"(base), [slope] "r"(slope.Bytes), [half] "m"(kHalf), [ftol] "m"(FtolSlot())
                     : MAPGEN_X87_CLOBBERS);
    return result;
}

/* fild num; fidiv den; fstp tbyte */
void MapGenPath::StoreRatio(Ext80 &out, int32_t num, int32_t den)
{
    __asm__ volatile("fildl  %[num]\n\t"
                     "fidivl %[den]\n\t"
                     "fstpt  (%[out])\n\t"
                     :
                     : [num] "m"(num), [den] "m"(den), [out] "r"(out.Bytes)
                     : MAPGEN_X87_CLOBBERS);
}

/* ---- 0x1A8075F0 ---- */

/* The neighbour value: 1 for kind 0 and for the kinds 0x60 .. 0x63, else 0. */
static int32_t OpenValue(engine::CellKind kind)
{
    return (kind == engine::CellKind::Water0 || (kind >= engine::CellKind::River0 && kind <= engine::CellKind::River3)) ? 1 : 0;
}

/* cdecl, arguments (x, y, index), ret 0. The original tests each neighbour's coordinates against the side:
 *   up-left and up need y-1 in range (up-left also x-1, up also x); right needs y and x+1; down-right needs y+1 and x+1;
 *   down needs y+1 and x; left needs y and x-1. */
int32_t MapGenPath::CountFreeNeighbours(int32_t x, int32_t y, int32_t index)
{
    const int32_t side = TerrainPasses::MapSide();
    const TerrainPasses::Cell *grid = TerrainPasses::PrimaryGrid();
    int32_t count = 0;

    if (y - 1 >= 0 && y - 1 < side) {
        if (x - 1 >= 0 && x - 1 < side) {
            count = OpenValue(grid[index - side - 1].Kind);
        }
        if (x >= 0 && x < side) {
            count += OpenValue(grid[index - side].Kind);
        }
    }
    if (y >= 0 && y < side && x + 1 >= 0 && x + 1 < side) {
        count += OpenValue(grid[index + 1].Kind);
    }
    if (y + 1 >= 0 && y + 1 < side) {
        if (x + 1 >= 0 && x + 1 < side) {
            count += OpenValue(grid[index + side + 1].Kind);
        }
        if (x >= 0 && x < side) {
            count += OpenValue(grid[index + side].Kind);
        }
    }
    if (y >= 0 && y < side && x - 1 >= 0 && x - 1 < side) {
        count += OpenValue(grid[index - 1].Kind);
    }
    return count;
}

/* ---- 0x1A807080 ---- */

/* thiscall, arguments (x1, y1, x2, y2), ret 0x10.
 *
 * Frame: the six directions are dirX = {-1, 0, 1, 1, 0, -1} (the table at esp+0x40) and dirY = {0, 1, 1, 0, -1, -1} (esp+0x58).
 * The walk head recomputes dx = x2 - x, dy = y2 - y from the current position on every pass. The start threshold is 3 * L with
 * L = trunc(sqrt(dx0^2 + dy0^2) / 4) from the first segment. */
void MapGenPath::Walk(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    static const int32_t kDirX[6] = {-1, 0, 1, 1, 0, -1};
    static const int32_t kDirY[6] = {0, 1, 1, 0, -1, -1};

    TerrainPasses::Cell *grid = TerrainPasses::PrimaryGrid();
    TerrainPasses::Cell *secondary = TerrainPasses::SecondaryGrid();
    const int32_t side = TerrainPasses::MapSide();

    int32_t cx = x1; /* esi */
    int32_t cy = y1; /* edi */

    const int32_t quarter = QuarterDistance(x2 - x1, y2 - y1);
    const int32_t negQuarter = -quarter;
    int32_t threshold = 3 * quarter;
    int32_t count = 0;     /* [esp+0x1C] */
    int32_t remaining = 0; /* [esp+0x18] */
    int32_t pickDirection = 0;      /* [esp+0x10] */
    bool flag = false;     /* byte [esp+0x74] */
    int32_t best = 0;      /* [esp+0x14] */

    for (;;) {
        /* the head: dx and dy from the current position */
        const int32_t dx = x2 - cx;
        const int32_t dy = y2 - cy;
        best = 0xFFFF7;

        /* the six directions: the distance from the target offset to each direction's offset, strict < keeps the first */
        for (int32_t k = 0; k < 6; ++k) {
            const int32_t d = SquaredDistance(dy - kDirY[k], dx - kDirX[k]);
            if (d < best) {
                best = d;
                if (remaining == 0) {
                    pickDirection = k;
                }
            }
        }

        /* one draw of the state: when its bits 16 and 17 are zero, the pick moves on by one (wrapping 5 -> 0, -1 -> 5) */
        {
            const uint32_t state = StepState();
            if ((state & 0x30000u) == 0 && remaining == 0 && best > 8) {
                pickDirection += 1;
                if (pickDirection == -1) {
                    pickDirection = 5;
                } else if (pickDirection == 6) {
                    pickDirection = 0;
                }
                remaining = 3;
            }
        }

        /* a count of the steps that are closer than the threshold */
        if (best < threshold) {
            count += 1;
            threshold += negQuarter;
        }

        /* the current cell: a cell of kind 0x10 gets the kind 0x60 + count and a random byte in the secondary grid */
        {
            const int32_t cur = side * cy + cx;
            if (grid[cur].Kind == engine::CellKind::Grass && !flag) {
                grid[cur].Kind = static_cast<engine::CellKind>(count + static_cast<int>(engine::CellKind::River0));
                secondary[cur].Unk3 = static_cast<uint8_t>(DrawRemainder());
            } else {
                flag = false;
            }
        }

        /* the step: the position moves by the pick's offset; the saved position is the one before the step */
        const int32_t previousY = cy;
        const int32_t previousX = cx;
        cy += kDirY[pickDirection];
        cx += kDirX[pickDirection];

        if (remaining != 0) {
            if ((remaining & 1) != 0) {
                pickDirection -= 1;
                if (pickDirection == -1) {
                    pickDirection = 5;
                }
            }
            remaining -= 1;
        }

        /* the six neighbours of the new position */
        for (int32_t j = 0; j < 6; ++j) {
            const int32_t offsetX = kDirX[j];
            const int32_t offsetY = kDirY[j];
            const int32_t neighbourY = cy + offsetY;
            const uint8_t kind = static_cast<uint8_t>(grid[neighbourY * side + offsetX + cx].Kind);
            const uint8_t kindGroup = static_cast<uint8_t>(kind & 0xF0);
            const bool candidate = kindGroup == 0x30 || kindGroup == 0x40 || kindGroup == 0x10 || kind == 8;

            if (candidate && kind != 0x10 && kind != 0x11) {
                /* the six offsets of the neighbour: an empty cell marks the old centre 0x63 and the new centre 0x10 */
                for (int32_t m = 0; m < 6; ++m) {
                    const int32_t innerStepX = kDirX[m];
                    const int32_t cellIndex = (cy + offsetY + innerStepX) * side + (cx + offsetX + innerStepX);
                    if (grid[cellIndex].Kind == engine::CellKind::Water0) {
                        best = 0;
                        grid[previousY * side + previousX].Kind = engine::CellKind::River3;
                        grid[cy * side + cx].Kind = engine::CellKind::Grass;
                    }
                }
                grid[neighbourY * side + offsetX + cx].Kind = engine::CellKind::Grass;
            }

            if (grid[neighbourY * side + offsetX + cx].Kind == engine::CellKind::Water0) {
                best = 0;
                grid[cy * side + cx].Kind = engine::CellKind::River3;
            }
            if (grid[neighbourY * side + offsetX + cx].Kind == engine::CellKind::GrassStony) {
                flag = true;
            }
        }

        if (best <= 3) {
            break;
        }
    }

    Trace(cx, cy);
}

/* ---- 0x1A807780 ---- */

/* cdecl, arguments (x, y), ret 0. Phase 1 draws up to TryCount points near (x, y) (x + a, y + b from the source, a then b) and
 * takes the first free-looking cell with one free neighbour. Phase 2 restarts the source and draws the second point, a cell of
 * kind 0 (the first one in draw order), then the line of kind 0 from the second point to the first one, along the larger
 * offset. The two points are the x/y of the original's argument slots; the second point is stored into the slots swapped. */
void MapGenPath::Trace(int32_t x, int32_t y)
{
    MapGenRandomSource &source = MapGenRandomSource::Global();
    TerrainPasses::Cell *grid = TerrainPasses::PrimaryGrid();
    const int32_t side = TerrainPasses::MapSide();

    source.Reset();
    const int32_t tries = TryCount();

    int32_t cx = 0;
    int32_t cy = 0;
    bool found = false;
    for (int32_t i = 0; i < tries && !found; ++i) {
        cx = x + source.NextValue();
        cy = y + source.NextValue();
        if (cx >= 0 && cx < side && cy >= 0 && cy < side) {
            const int32_t index = side * cy + cx;
            if (grid[index].Kind == engine::CellKind::River3 && CountFreeNeighbours(cx, cy, index) == 1) {
                found = true;
            }
        }
    }
    if (!found) {
        return;
    }

    source.Reset();
    bool found2 = false;
    int32_t sx = 0;
    int32_t sy = 0;
    for (int32_t i = 0; i < tries && !found2; ++i) {
        sx = source.NextValue() + x;
        sy = source.NextValue() + y;
        if (sx >= 0 && sx < side && sy >= 0 && sy < side && grid[side * sy + sx].Kind == engine::CellKind::Water0) {
            found2 = true;
        }
    }
    if (!found2) {
        return;
    }

    /* the original stores sy into the x slot and sx into the y slot; the values are used by these names below */
    const int32_t deltaY = sy - cy;
    const int32_t deltaX = sx - cx;
    const int32_t absDy = deltaY < 0 ? -deltaY : deltaY;
    const int32_t absDx = deltaX < 0 ? -deltaX : deltaX;

    if (absDx >= absDy) {
        /* x major: one cell per x step, the y of each step is rounded from the slope */
        Ext80 slope = {};
        if (deltaY != 0) {
            StoreRatio(slope, absDy, absDx);
        }
        int32_t curX = sx;
        int32_t yPrev = sy;
        for (int32_t k = 1; k <= absDx; ++k) {
            grid[side * yPrev + curX].Kind = engine::CellKind::Water0;
            const int32_t roundedY = deltaY < 0 ? RoundCoordinate(slope, sy, k) : RoundCoordinate(slope, sy, -k);
            grid[side * roundedY + curX].Kind = engine::CellKind::Water0;
            if (deltaX >= 0) {
                curX -= 1;
            } else {
                curX += 1;
            }
            yPrev = roundedY;
        }
    } else {
        /* y major: one cell per y step, the x of each step is rounded from the slope */
        Ext80 slope = {};
        if (deltaX != 0) {
            StoreRatio(slope, absDx, absDy);
        }
        int32_t xPrev = sx;
        int32_t curY = sy;
        for (int32_t k = 1; k <= absDy; ++k) {
            grid[side * curY + xPrev].Kind = engine::CellKind::Water0;
            const int32_t roundedX = deltaX < 0 ? RoundCoordinate(slope, sx, k) : RoundCoordinate(slope, sx, -k);
            grid[side * curY + roundedX].Kind = engine::CellKind::Water0;
            if (deltaY >= 0) {
                curY -= 1;
            } else {
                curY += 1;
            }
            xPrev = roundedX;
        }
    }
}

/* ---- thunks: the original calling convention and ret N ---- */

void CC_THISCALL MapGenHook_MapGenPath_Walk(void *self, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    (void)self;
    MapGenPath::Walk(x1, y1, x2, y2);
}

void CC_CDECL MapGenHook_MapGenPath_Trace(int32_t x, int32_t y) { MapGenPath::Trace(x, y); }

int32_t CC_CDECL MapGenHook_MapGenPath_CountFreeNeighbours(int32_t x, int32_t y, int32_t index)
{
    return MapGenPath::CountFreeNeighbours(x, y, index);
}

} /* namespace mapgenerator */
} /* namespace engine */
