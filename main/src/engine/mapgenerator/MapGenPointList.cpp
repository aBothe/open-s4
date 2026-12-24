/*
 * MapGenPointList.cpp - the array release of MapGenerator.dll's point list.
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenAllocator.hpp"
#include "engine/mapgenerator/MapGenGrid.hpp"
#include "engine/mapgenerator/MapGenPath.hpp"
#include "engine/mapgenerator/MapGenPointList.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"

namespace engine {
namespace mapgenerator {

namespace {

/* T of the listing: fild v; fadd bias; fmul [0x1A809050]; fadd 50.0f; call 0x1A807D00 (_ftol). The x87 chain runs in extended
 * precision as the original does; the store switches the control word to truncation, as _ftol does, and restores it. */
int32_t GridCoord(int32_t v, float bias)
{
    static const float kFifty = 50.0f;
    int64_t result = 0;
    unsigned short oldCw = 0;
    unsigned short chopCw = 0;
    __asm__ volatile(
        "fildl   %[v]\n\t"
        "fadds   %[bias]\n\t"
        "fmuls   %[scale]\n\t"
        "fadds   %[fifty]\n\t"
        "fnstcw  %[oldcw]\n\t"
        "movw    %[oldcw], %%ax\n\t"
        "orw     $0x0C00, %%ax\n\t"
        "movw    %%ax, %[chopcw]\n\t"
        "fldcw   %[chopcw]\n\t"
        "fistpll %[result]\n\t"
        "fldcw   %[oldcw]\n\t"
        : [result] "=m"(result), [oldcw] "=m"(oldCw), [chopcw] "=m"(chopCw)
        : [v] "m"(v), [bias] "m"(bias), [scale] "m"(MapGenPointList::Scale()), [fifty] "m"(kFifty)
        : "ax", "memory");
    return static_cast<int32_t>(result);
}

/* the test of the path builder for a neighbour: the cell is not 0, 0x66 or 0x6A */
bool IsOpenForPath(const MapGenGrid *grid, int32_t x, int32_t y)
{
    const int32_t cell = grid->CellAt(x, y);
    return cell != 0 && cell != 0x66 && cell != 0x6A;
}

} /* namespace */

/* 0x1A806BB0 (thiscall, ret 8):
 *   sub esp,8; push ebx; push esi; push edi; mov esi,ecx;
 *   xs = new(8) -> [esi+4]; ys = new(8) -> [esi+8]; count = 2 ([esi] = 2); x local = arg1 (E-4), y local = arg2 (E-8).
 *   side = grid->Side() (grid = [0x1A809070]). When x != 0, x != side-2, y != 0 and y != side-2: flood(&x, &y, 0, 0); on
 *   failure count = 0 and return. i = 0x1A807460(T(x), T(y)) (T = GridCoord with bias 1.0); when i == -1: count = 0, return.
 *   [1] = (i % W, i / W) with W = [0x1A809034]; [0] = (T(arg1), T(arg2)) from the ORIGINAL arguments. Return this. */
MapGenPointList *MapGenPointList::InitPair(int32_t x, int32_t y)
{
    xs = static_cast<int32_t *>(MapGenAllocator::Allocate(8));
    ys = static_cast<int32_t *>(MapGenAllocator::Allocate(8));
    count = 2;

    MapGenGrid *grid = MapGenGrid::Current();
    const int32_t side = grid->Side();

    int32_t sx = x;
    int32_t sy = y;
    if (x != 0 && x != side - 2 && y != 0 && y != side - 2) {
        if (!grid->FloodFindNearest(&sx, &sy, 0, 0)) {
            count = 0;
            return this;
        }
    }

    const int32_t i = FindClearCell(GridCoord(sx, 1.0f), GridCoord(sy, 1.0f));
    if (i == -1) {
        count = 0;
        return this;
    }

    const int32_t w = TerrainPasses::MapSide();
    xs[1] = i % w;
    ys[1] = i / w;
    xs[0] = GridCoord(x, 1.0f);
    ys[0] = GridCoord(y, 1.0f);
    return this;
}

/* 0x1A806CF0 (thiscall, ret 0xC):
 *   push ecx; push ebp; push esi; push edi; edi = n ([E+0xC]); ebp = this;
 *   xs = new(n*4) -> [ebp+4]; ys = new(n*4) -> [ebp+8]; x copy at E+0xC, y copy at E-4 (from args E+4 and E+8);
 *   [ebp] = n; flood(&xcopy, &ycopy, 0, 0): on failure [ebp] = 0 and return ebp.
 *   side = grid->Side(). i = 0x1A807460(T(xcopy), T(ycopy)) with T = GridCoord bias 0.5.
 *   xs[n-1] = i % W; ys[n-1] = i / W (no check for -1, as the original).
 *   if CellAt(xcopy, ycopy) == 1: SetCell(xcopy, ycopy, 0x67).
 *   for k = n-2 down to 0 (not run when n < 2): moved = false; first of the four steps that is open:
 *     x+1 < side; y+1 < side; x-1 > 0; y-1 > 0 (each: the cell next to it is open, see IsOpenForPath);
 *     a step moves the current point and sets moved. Then if CellAt(x,y) == 1: SetCell(x,y,0x67).
 *     xs[k] = T(x); ys[k] = T(y); when not moved, [ebp] = 0 (the loop goes on). Return ebp. */
MapGenPointList *MapGenPointList::InitPath(int32_t x, int32_t y, int32_t n)
{
    const unsigned bytes = static_cast<unsigned>(n) * 4u;
    xs = static_cast<int32_t *>(MapGenAllocator::Allocate(bytes));
    ys = static_cast<int32_t *>(MapGenAllocator::Allocate(bytes));
    count = n;

    MapGenGrid *grid = MapGenGrid::Current();
    int32_t xc = x;
    int32_t yc = y;
    if (!grid->FloodFindNearest(&xc, &yc, 0, 0)) {
        count = 0;
        return this;
    }

    const int32_t side = grid->Side();
    const int32_t w = TerrainPasses::MapSide();

    const int32_t i = FindClearCell(GridCoord(xc, 0.5f), GridCoord(yc, 0.5f));
    xs[n - 1] = i % w;
    ys[n - 1] = i / w;

    if (grid->CellAt(xc, yc) == 1)
        grid->SetCell(xc, yc, 0x67);

    for (int32_t k = n - 2; k >= 0; --k) {
        bool moved = false;
        if (xc + 1 < side && IsOpenForPath(grid, xc + 1, yc)) {
            ++xc;
            moved = true;
        } else if (yc + 1 < side && IsOpenForPath(grid, xc, yc + 1)) {
            ++yc;
            moved = true;
        } else if (xc - 1 > 0 && IsOpenForPath(grid, xc - 1, yc)) {
            --xc;
            moved = true;
        } else if (yc - 1 > 0 && IsOpenForPath(grid, xc, yc - 1)) {
            --yc;
            moved = true;
        }

        if (grid->CellAt(xc, yc) == 1)
            grid->SetCell(xc, yc, 0x67);
        xs[k] = GridCoord(xc, 0.5f);
        ys[k] = GridCoord(yc, 0.5f);
        if (!moved)
            count = 0;
    }
    return this;
}

/* 0x1A807460 (stdcall, ret 8). The original's listing, in short:
 *   total = W*W; visited = malloc(total), zeroed; start = W*y + x; visited[start] = 1; queue[0] = start; head = 0; tail = 1;
 *   while head != tail: cur = queue[head]; head = (head+1) & 0x3FF; for dir 0..5:
 *     cand = 0 (the value kept by the jumps that skip a neighbour, so visited[0] is tested for those, as the original does);
 *     dir 0: cur-W-1 (when >= 0); 1: cur-W (when >= 0); 2: cur-1 (when >= 0); 3: cur+1 (when < total);
 *     4: cur+W (when < total); 5: cur+W+1 (when < total).
 *     if visited[cand] is set: next dir. visited[cand] = 1; queue[tail] = cand; tail = (tail+1) & 0x3FF;
 *     if the kind byte of the cell cand (terrain table at 0x1A80905C, byte +1 of each 4-byte cell) is 0: free, return cand.
 *   free(visited); return -1. */
int32_t MapGenPointList::FindClearCell(int32_t x, int32_t y)
{
    const int32_t w = TerrainPasses::MapSide();
    const int32_t total = w * w;

    uint8_t *visited = static_cast<uint8_t *>(MapGenAllocator::MallocBytes(static_cast<unsigned>(total)));
    for (int32_t i = 0; i < total; ++i)
        visited[i] = 0;

    int32_t queue[1024];
    int32_t head = 0;
    int32_t tail = 1;

    const int32_t start = w * y + x;
    visited[start] = 1;
    queue[0] = start;

    while (head != tail) {
        const int32_t cur = queue[head];
        head = (head + 1) & 0x3FF;

        for (int32_t dir = 0; dir < 6; ++dir) {
            int32_t cand = 0;
            switch (dir) {
            case 0: {
                const int32_t t = cur - w - 1;
                if (t >= 0)
                    cand = t;
                break;
            }
            case 1: {
                const int32_t t = cur - w;
                if (t >= 0)
                    cand = t;
                break;
            }
            case 2: {
                const int32_t t = cur - 1;
                if (t >= 0)
                    cand = t;
                break;
            }
            case 3: {
                const int32_t t = cur + 1;
                if (t < total)
                    cand = t;
                break;
            }
            case 4: {
                const int32_t t = w + cur;
                if (t < total)
                    cand = t;
                break;
            }
            default: {
                const int32_t t = cur + w + 1;
                if (t < total)
                    cand = t;
                break;
            }
            }

            if (visited[cand] != 0)
                continue;
            visited[cand] = 1;
            queue[tail] = cand;
            tail = (tail + 1) & 0x3FF;

            if (TerrainPasses::PrimaryGrid()[cand].Kind == engine::CellKind::Water0) {
                MapGenAllocator::Free(visited);
                return cand;
            }
        }
    }

    MapGenAllocator::Free(visited);
    return -1;
}

/* 0x1A807020 (thiscall, ret 0):
 *   push esi; mov esi,ecx; mov eax,[esi+4]; push eax; call 0x1A807CE0; mov ecx,[esi+8]; push ecx; call 0x1A807CE0;
 *   add esp,8; pop esi; ret */
void MapGenPointList::ReleaseArrays()
{
    MapGenAllocator::Free(xs);
    MapGenAllocator::Free(ys);
}

/* 0x1A807040 (thiscall, ret 0):
 *   edi = this; esi = 0; if (count - 1 <= 0) return;
 *   loop: push ys[esi+1]; push xs[esi+1]; ... call 0x1A807080 with (xs[esi], ys[esi], xs[esi+1], ys[esi+1]);
 *         esi++; while (esi < count - 1)  (count is read again each time) */
void MapGenPointList::WalkSegments()
{
    for (int32_t i = 0; i < count - 1; ++i) {
        MapGenPath::Walk(xs[i], ys[i], xs[i + 1], ys[i + 1]);
    }
}

/* ---- thunk: original calling convention and ret N ---- */

void CC_THISCALL MapGenHook_MapGenPointList_ReleaseArrays(MapGenPointList *self) { self->ReleaseArrays(); }
void CC_THISCALL MapGenHook_MapGenPointList_WalkSegments(MapGenPointList *self) { self->WalkSegments(); }
MapGenPointList *CC_THISCALL MapGenHook_MapGenPointList_InitPair(MapGenPointList *self, int32_t x, int32_t y) { return self->InitPair(x, y); }
MapGenPointList *CC_THISCALL MapGenHook_MapGenPointList_InitPath(MapGenPointList *self, int32_t x, int32_t y, int32_t n) { return self->InitPath(x, y, n); }
int32_t CC_STDCALL MapGenHook_MapGenPointList_FindClearCell(int32_t x, int32_t y) { return MapGenPointList::FindClearCell(x, y); }

} /* namespace mapgenerator */
} /* namespace engine */
