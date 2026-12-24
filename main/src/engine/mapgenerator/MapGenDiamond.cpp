/*
 * MapGenDiamond.cpp - the base class of the diamond walkers (0x1A801630, 0x1A801C60, 0x1A8017E0).
 */
#include "engine/mapgenerator/MapGenDiamond.hpp"
#include "engine/mapgenerator/MapGenLcg.hpp"

namespace engine {
namespace mapgenerator {

namespace {

typedef void (CC_THISCALL *VoidPairSlot)(void *self, int32_t a, int32_t b);

/* the function stored in slot `index` of the object's own vtable (the first dword of the object) */
void *VTableSlot(const void *self, unsigned index)
{
    void *const *vt = *reinterpret_cast<void *const *const *>(self);
    return vt[index];
}

int32_t AbsOf(int32_t v)
{
    return v < 0 ? -v : v;
}

/* the offset of the random placement: rem - H/4, where rem = (step >> 16) mod (H/2) with an unsigned divide
 * (the listing uses sar 1 for H/2 and sar 2 with the cdq fix-up for H/4, which is C's signed division) */
int32_t RandomOffset(int32_t h)
{
    const uint32_t step = MapGenLcg::Current()->Next();
    const uint32_t rem = (step >> 16) % static_cast<uint32_t>(h >> 1);
    return static_cast<int32_t>(rem) - h / 4;
}

} /* namespace */

/* 0x1A801630 (thiscall, ret 0x20). Listing order:
 *   vtable 0x1A808078; [+0x20] = a8; WordGrid::Clear(a8); [+4] = a5; [+8] = a6; [+0xC] = a7;
 *   X0 part: if a1 > a6 -> [+0x10] = a1 (offset 0); else [+0x10] = a6 and offset = RandomOffset(a6)
 *   Y0 part: if a2 > a6 -> [+0x14] = a2 (offset 0); else [+0x14] = a6 and offset = RandomOffset(a6)
 *   X1 part: if a3 < a7 - a6 -> [+0x18] = a3; else [+0x18] = a7 - a6 and offset = RandomOffset(a6)
 *   Y1 part: if a4 < a7 - a6 -> [+0x1C] = a4; else [+0x1C] = a7 - a6 and offset = RandomOffset(a6)
 *   X0 += offX, X1 += offX, Y0 += offY, Y1 += offY (the offsets are the registers ecx and edi at the end)
 *   [+0x24] = X0 - 10; [+0x28] = Y0 - 10.
 * The offX register is overwritten by the X1 part and the offY register by the Y1 part, as in the listing. */
MapGenDiamond *MapGenDiamond::Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4,
                                        int32_t a5, int32_t a6, int32_t a7, WordGrid *a8)
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A808078u));
    Grid = a8;
    a8->Clear();
    RectWidth = a5;
    RectHeight = a6;
    Side = a7;

    int32_t offX = 0; /* ecx */
    int32_t offY = 0; /* edi */

    if (a1 > a6) {
        X0 = a1;
    } else {
        X0 = a6;
        offX = RandomOffset(a6);
    }

    if (a2 > a6) {
        Y0 = a2;
    } else {
        Y0 = a6;
        offY = RandomOffset(a6);
    }

    if (a3 < a7 - a6) {
        X1 = a3;
    } else {
        X1 = a7 - a6;
        offX = RandomOffset(a6);
    }

    if (a4 < a7 - a6) {
        Y1 = a4;
    } else {
        Y1 = a7 - a6;
        offY = RandomOffset(a6);
    }

    X0 += offX;
    Y0 += offY;
    X1 += offX;
    Y1 += offY;
    OriginX = X0 - 10;
    OriginY = Y0 - 10;
    return this;
}

/* 0x1A801C60 (thiscall, ret 8): edx = arg1 - [+0x24]; eax = arg2 - [+0x28]; push 1; push eax; push edx;
 * Grid->Set (0x1A801D10) with v = 1 */
void MapGenDiamond::MarkCell(int32_t x, int32_t y)
{
    Grid->Set(x - OriginX, y - OriginY, 1);
}

/* 0x1A8017E0 (thiscall, ret 0). The listing's loop variables map as: edi/esi = the current cell (x, y), ebx/ebp = the
 * remaining steps dx/dy (set once per edge and then changed by the moves), nx/ny = the edge end point.
 * PickBranch(|dx|, |dy|) gives 1, 2 or 3 and selects the move; the default (anything else) only marks. */
void MapGenDiamond::DrawEdges()
{
    if (X1 - X0 < 14)
        return;
    if (Y1 - Y0 < 14)
        return;

    const int32_t midX = X0 + (X1 - X0) / 2;
    const int32_t midY = Y0 + (Y1 - Y0) / 2;

    /* the four diamond corners: xs = {midX, X0, midX, X1}, ys = {Y0, midY, Y1, midY} (listing [esp+0x20..0x3C]) */
    const int32_t xs[4] = {midX, X0, midX, X1};
    const int32_t ys[4] = {Y0, midY, Y1, midY};

    int32_t x = 0, y = 0, nx = 0, ny = 0, dx = 0, dy = 0, c = 0;

    for (int32_t i = 0; i < 4; ++i) {
        x = xs[i];
        y = ys[i];
        nx = xs[(i + 1) & 3];
        ny = ys[(i + 1) & 3];
        dx = nx - x;
        dy = ny - y;

    loopHead:
        if (x == nx && y == ny)
            continue;

        c = MapGenLcg::PickBranch(AbsOf(dx), AbsOf(dy));
        if (c == 1)
            goto case1;
        if (c == 2)
            goto case2;
        if (c == 3)
            goto case3;
        goto markOnly;

    case3: /* listing 0x1A8018B6 */
        if (nx > x)
            goto case3Up;
        if (ny < y)
            goto case3Common;
        if (x <= 0)
            goto case3Common;
        x -= 1;
        dx += 1;
        goto markOnly;

    case3Up: /* listing 0x1A8018CF: nx > x */
        if (ny <= y)
            goto case3Common;
        if (y >= Side - 1)
            goto case3Common;
        y += 1;
        dy -= 1;
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;

    case3Common: /* listing 0x1A8018EE */
        if (nx < x)
            goto case3Left;
        if (ny > y)
            goto markOnly;
        if (x >= Side - 1)
            goto markOnly;
        x += 1;
        dx -= 1;
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;

    case3Left: /* listing 0x1A80198C: nx < x */
        if (ny >= y)
            goto markOnly;
        if (y <= 0)
            goto markOnly;
        y -= 1;
        dy += 1;
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;

    case1: /* listing 0x1A8019CE: the x steps only */
        if (nx > x) {
            if (x < Side - 1) {
                x += 1;
                dx -= 1;
            }
        } else if (nx < x) {
            if (x > 0) {
                x -= 1;
                dx += 1;
            }
        }
        goto markOnly;

    case2: /* listing 0x1A801926 */
        if (nx >= x)
            goto case2Right;
        if (ny > y) {
            if (y < Side - 1) {
                y += 1;
                dy -= 1;
                reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
                goto loopHead;
            }
        }
        goto case2Common;

    case2Right: /* listing 0x1A801958: nx >= x */
        if (ny < y)
            goto case2Common;
        if (x >= Side - 1)
            goto case2Common;
        if (y >= Side - 1)
            goto case2Common;
        x += 1;
        dx -= 1;
        y += 1;
        dy -= 1;
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;

    case2Common: /* listing 0x1A801988 (the 0x1A801984 entry falls in here with ny reloaded) */
        if (nx <= x)
            goto case2Left;
        if (ny >= y)
            goto markOnly;
        if (y <= 0)
            goto markOnly;
        y -= 1;
        dy += 1;
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;

    case2Left: /* listing 0x1A8019AA: nx <= x */
        if (ny > y)
            goto markOnly;
        if (x <= 0)
            goto markOnly;
        if (y <= 0)
            goto markOnly;
        x -= 1;
        dx += 1;
        y -= 1;
        dy += 1;
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;

    markOnly: /* listing 0x1A8019EE */
        reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotMarkCell))(this, x, y);
        goto loopHead;
    }

    /* listing 0x1A801A10: Flood (vtable slot 0) from the centre of the rectangle */
    reinterpret_cast<VoidPairSlot>(VTableSlot(this, kSlotFlood))(this, midX, midY);
}

} /* namespace mapgenerator */
} /* namespace engine */

/* ---- thunks: original calling convention and ret N ---- */

engine::mapgenerator::MapGenDiamond *CC_THISCALL MapGenHook_MapGenDiamond_Construct(engine::mapgenerator::MapGenDiamond *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7, engine::mapgenerator::WordGrid *a8)
{
    return self->Construct(a1, a2, a3, a4, a5, a6, a7, a8);
}

void CC_THISCALL MapGenHook_MapGenDiamond_MarkCell(engine::mapgenerator::MapGenDiamond *self, int32_t x, int32_t y)
{
    self->MarkCell(x, y);
}

void CC_THISCALL MapGenHook_MapGenDiamond_DrawEdges(engine::mapgenerator::MapGenDiamond *self)
{
    self->DrawEdges();
}
