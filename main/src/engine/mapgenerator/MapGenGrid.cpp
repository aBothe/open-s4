/*
 * MapGenGrid.cpp - the byte grid of MapGenerator.dll. The thunks at the bottom keep the calling convention and the ret N
 * of each original entry; the bodies follow the listing (loop order, bounds checks, signed compares).
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenAllocator.hpp"
#include "engine/mapgenerator/MapGenGrid.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A802A40 (thiscall, ret 4):
 *   mov eax,[esp+4]; push esi; mov esi,ecx; push edi; mov ecx,eax; imul ecx,eax; push ecx;
 *   mov [esi+4],eax; call 0x1A807CEC; mov ecx,[esi+4]; mov edi,eax; imul ecx,ecx; mov edx,ecx;
 *   xor eax,eax; shr ecx,2; mov [esi],edi; rep stosd; mov ecx,edx; and ecx,3; rep stosb; mov eax,esi; ret 4
 * Verified: side is stored before the allocation, the allocation is side*side, the zeroed count is side*side bytes. */
MapGenGrid *MapGenGrid::Allocate(int32_t sideLength)
{
    side = sideLength;
    const uint32_t count = static_cast<uint32_t>(sideLength) * static_cast<uint32_t>(sideLength);
    cells = static_cast<uint8_t *>(MapGenAllocator::Allocate(count));
    for (uint32_t i = 0; i < count; ++i)
        cells[i] = 0;
    return this;
}

/* 0x1A802A80 (thiscall, ret 0): mov eax,[ecx]; push eax; call 0x1A807CE0; pop ecx; ret */
void MapGenGrid::Release()
{
    MapGenAllocator::Free(cells);
}

/* 0x1A802A90 (thiscall, ret 8):
 *   mov eax,[ecx+4]; push esi; mov esi,[esp+8]; cmp esi,eax; jge fail; mov edx,[esp+0xC]; cmp edx,eax; jge fail;
 *   imul eax,edx; mov edx,[ecx]; add eax,edx; xor ecx,ecx; mov cl,[eax+esi]; ...; ret 8; fail: or eax,-1
 * The lower bound is not checked (only jge), as in the original. */
int32_t MapGenGrid::CellAt(int32_t x, int32_t y) const
{
    if (x >= side || y >= side)
        return -1;
    return cells[side * y + x];
}

/* 0x1A802AC0 (thiscall, ret 0xC): same bounds test as CellAt; mov byte [eax+esi], cl with cl = third argument. */
void MapGenGrid::SetCell(int32_t x, int32_t y, uint8_t value)
{
    if (x >= side || y >= side)
        return;
    cells[side * y + x] = value;
}

/* 0x1A802AF0 (thiscall, ret 4):
 *   mov eax,[ecx+4]; mov edx,eax; imul edx,eax; mov eax,[esp+4]; cmp eax,edx; jge fail; mov ecx,[ecx];
 *   xor edx,edx; mov dl,[ecx+eax]; mov eax,edx; ret 4; fail: or eax,-1 */
int32_t MapGenGrid::RawAt(int32_t index) const
{
    if (index >= side * side)
        return -1;
    return cells[index];
}

namespace {

int32_t Abs32(int32_t v)
{
    return v < 0 ? -v : v;
}

} /* namespace */

/* 0x1A8027D0 (thiscall, ret 0x10). Listing summary (the stack slots are the arguments and the locals of the frame 0x420):
 *   arguments: [E+4] x pointer, [E+8] y pointer, [E+0xC] value (dword), [E+0x10] onlyNonZero (byte).
 *   start = (*x, *y); visited = operator new(side*side), zeroed; visited[start] = 1; queue[0] = start; head = 0; tail = 1.
 *   best = (0x400, 0x400) (the locals at +0x10 / +0x14 are initialised to 0x400 before the loop).
 *   while head != tail: cur = queue[head]; head = (head+1) & 0xFF; for dir 0..7:
 *     x = cur % side, y = cur / side (recomputed for each dir); the neighbour of dir is taken in this order:
 *       0 (x-1,y-1)  1 (x,y-1)  2 (x+1,y-1)  3 (x-1,y)  4 (x+1,y)  5 (x,y+1)  6 (x+1,y+1)  7 (x-1,y+1)
 *     a neighbour outside the grid (the jge/jl tests) is a no-op: the code then tests visited[cur], which is always set.
 *     index = y*side + x; if visited[index] is set: next dir. visited[index] = 1 (set before the onlyNonZero test).
 *     if onlyNonZero and cells[index] == 0: next dir. queue[tail] = index; tail = (tail+1) & 0xFF.
 *     if cells[index] != value: next dir. dist = |y - Y0| + |x - X0| with (X0, Y0) = the original *x, *y; the best dist is
 *     |bestY - Y0| + |bestX - X0|; when dist < best (signed jge), best = (x, y).
 *   free(visited). When bestX != 0x400 or bestY != 0x400: *x = bestX, *y = bestY, al = 1. Else al = 0, nothing written.
 * Verified: the start is not a candidate. The ring queue wraps at 256 entries as the original does. */
bool MapGenGrid::FloodFindNearest(int32_t *x, int32_t *y, int32_t value, uint8_t onlyNonZero)
{
    const int32_t startX = *x;
    const int32_t startY = *y;
    const int32_t s = side;
    const uint32_t count = static_cast<uint32_t>(s) * static_cast<uint32_t>(s);

    uint8_t *visited = static_cast<uint8_t *>(MapGenAllocator::Allocate(count));
    for (uint32_t i = 0; i < count; ++i)
        visited[i] = 0;

    int32_t queue[256];
    int32_t head = 0;
    int32_t tail = 1;
    int32_t bestX = 0x400;
    int32_t bestY = 0x400;

    const int32_t startIndex = s * startY + startX;
    visited[startIndex] = 1;
    queue[0] = startIndex;

    while (head != tail) {
        const int32_t cur = queue[head];
        head = (head + 1) & 0xFF;

        for (int32_t dir = 0; dir < 8; ++dir) {
            const int32_t cx = cur % s;
            const int32_t cy = cur / s;
            int32_t nx = cx;
            int32_t ny = cy;
            bool inside = false;
            switch (dir) {
            case 0:
                inside = cx - 1 >= 0 && cy - 1 >= 0;
                nx = cx - 1;
                ny = cy - 1;
                break;
            case 1:
                inside = cy - 1 >= 0;
                ny = cy - 1;
                break;
            case 2:
                inside = cx + 1 < s && cy - 1 >= 0;
                nx = cx + 1;
                ny = cy - 1;
                break;
            case 3:
                inside = cx - 1 >= 0;
                nx = cx - 1;
                break;
            case 4:
                inside = cx + 1 < s;
                nx = cx + 1;
                break;
            case 5:
                inside = cy + 1 < s;
                ny = cy + 1;
                break;
            case 6:
                inside = cx + 1 < s && cy + 1 < s;
                nx = cx + 1;
                ny = cy + 1;
                break;
            default: /* 7 */
                inside = cx - 1 >= 0 && cy + 1 < s;
                nx = cx - 1;
                ny = cy + 1;
                break;
            }
            if (!inside)
                continue;

            const int32_t index = s * ny + nx;
            if (visited[index] != 0)
                continue;
            visited[index] = 1;
            if (onlyNonZero != 0 && cells[index] == 0)
                continue;

            queue[tail] = index;
            tail = (tail + 1) & 0xFF;

            if (static_cast<int32_t>(cells[index]) != value)
                continue;

            const int32_t dNew = Abs32(ny - startY) + Abs32(nx - startX);
            const int32_t dBest = Abs32(bestY - startY) + Abs32(bestX - startX);
            if (dNew < dBest) {
                bestX = nx;
                bestY = ny;
            }
        }
    }

    MapGenAllocator::Free(visited);
    if (bestX != 0x400 || bestY != 0x400) {
        *x = bestX;
        *y = bestY;
        return true;
    }
    return false;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL MapGenHook_MapGenGrid_FloodFindNearest(MapGenGrid *self, int32_t *x, int32_t *y, int32_t value, uint8_t onlyNonZero)
{
    return self->FloodFindNearest(x, y, value, onlyNonZero);
}

MapGenGrid *CC_THISCALL MapGenHook_MapGenGrid_Allocate(MapGenGrid *self, int32_t sideLength) { return self->Allocate(sideLength); }
void CC_THISCALL MapGenHook_MapGenGrid_Release(MapGenGrid *self) { self->Release(); }
int32_t CC_THISCALL MapGenHook_MapGenGrid_CellAt(MapGenGrid *self, int32_t x, int32_t y) { return self->CellAt(x, y); }
void CC_THISCALL MapGenHook_MapGenGrid_SetCell(MapGenGrid *self, int32_t x, int32_t y, uint8_t value) { self->SetCell(x, y, value); }
int32_t CC_THISCALL MapGenHook_MapGenGrid_RawAt(MapGenGrid *self, int32_t index) { return self->RawAt(index); }

} /* namespace mapgenerator */
} /* namespace engine */
