/*
 * MapGenDiamond.cpp - the base class of the diamond walkers (0x1A801630, 0x1A801C60, 0x1A8017E0).
 */
#include "engine/mapgenerator/MapGenDiamond.hpp"
#include "engine/mapgenerator/MapGenLcg.hpp"

namespace engine {
namespace mapgenerator {

namespace {

typedef void (CC_THISCALL *VoidPairSlot)(void *self, int32_t first, int32_t second);

/* the function stored in slot `index` of the object's own vtable (the first dword of the object) */
void *VTableSlot(const void *self, unsigned index)
{
    void *const *vt = *reinterpret_cast<void *const *const *>(self);
    return vt[index];
}

int32_t AbsOf(int32_t value)
{
    return value < 0 ? -value : value;
}

/* the offset of the random placement: remainder - H/4, where remainder = (step >> 16) mod (H/2) with an unsigned divide
 * (the listing uses sar 1 for H/2 and sar 2 with the cdq fix-up for H/4, which is C's signed division) */
int32_t RandomOffset(int32_t margin)
{
    const uint32_t step = MapGenLcg::Current()->Next();
    const uint32_t remainder = (step >> 16) % static_cast<uint32_t>(margin >> 1);
    return static_cast<int32_t>(remainder) - margin / 4;
}

} /* namespace */

/* 0x1A801630 (thiscall, ret 0x20). Listing order:
 *   vtable 0x1A808078; [+0x20] = grid; WordGrid::Clear(grid); [+4] = paintValue; [+8] = margin; [+0xC] = side;
 *   X0 part: if left > margin -> [+0x10] = left (offset 0); else [+0x10] = margin and offset = RandomOffset(margin)
 *   Y0 part: if top > margin -> [+0x14] = top (offset 0); else [+0x14] = margin and offset = RandomOffset(margin)
 *   X1 part: if right < side - margin -> [+0x18] = right; else [+0x18] = side - margin and offset = RandomOffset(margin)
 *   Y1 part: if bottom < side - margin -> [+0x1C] = bottom; else [+0x1C] = side - margin and offset = RandomOffset(margin)
 *   X0 += offX, X1 += offX, Y0 += offY, Y1 += offY (the offsets are the registers ecx and edi at the end)
 *   [+0x24] = X0 - 10; [+0x28] = Y0 - 10.
 * The offX register is overwritten by the X1 part and the offY register by the Y1 part, as in the listing. */
MapGenDiamond *MapGenDiamond::Construct(int32_t left, int32_t top, int32_t right, int32_t bottom,
                                        int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid)
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A808078u));
    Grid = grid;
    grid->Clear();
    PaintValue = paintValue;
    RectHeight = margin;
    Side = side;

    int32_t offX = 0; /* ecx */
    int32_t offY = 0; /* edi */

    if (left > margin) {
        X0 = left;
    } else {
        X0 = margin;
        offX = RandomOffset(margin);
    }

    if (top > margin) {
        Y0 = top;
    } else {
        Y0 = margin;
        offY = RandomOffset(margin);
    }

    if (right < side - margin) {
        X1 = right;
    } else {
        X1 = side - margin;
        offX = RandomOffset(margin);
    }

    if (bottom < side - margin) {
        Y1 = bottom;
    } else {
        Y1 = side - margin;
        offY = RandomOffset(margin);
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

    int32_t x = 0, y = 0, nx = 0, ny = 0, dx = 0, dy = 0, branch = 0;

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

        branch = MapGenLcg::PickBranch(AbsOf(dx), AbsOf(dy));
        if (branch == 1)
            goto case1;
        if (branch == 2)
            goto case2;
        if (branch == 3)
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

/* 0x1A801A40 (thiscall, ret 8; 0x814-byte frame). Frame map (ESP after the four pushes, E = entry ESP):
 *   queue[512] at E-0x800 (the start index is queue[0]), head at E-0x808, tail at E-0x804, count = Side*Side at E-0x810.
 * Start: x = [E+4], y = [E+8]; queue[0] = Side*y + x; head = 0; tail = 1; slot 2 (x, y) (Bump on the start cell).
 * Outer loop: cur = queue[head]; head = (head + 1) & 0x1FF; then for dir 0..5 (the jump table at 0x1A801B70):
 *   dir 0: cur - Side - 1, rejected when below 0; dir 1: cur - Side, rejected when below 0;
 *   dir 2: cur - 1, rejected when below 0;    dir 3: cur + 1, rejected at or above count;
 *   dir 4: cur + Side, rejected at or above count; dir 5: cur + Side + 1, rejected at or above count.
 * A rejected step keeps the candidate at 0 (cell 0 is still tested). cand -> (nx = cand % Side, ny = cand / Side)
 * (signed idiv). When Grid->Get(nx - OriginX, ny - OriginY) is 0: queue[tail] = cand, tail = (tail + 1) & 0x1FF,
 * slot 2 (nx, ny). The outer loop runs while head != tail. */
void MapGenDiamond::Flood(int32_t x, int32_t y)
{
    const int32_t side = Side;
    const int32_t count = side * side;
    int32_t queue[512];
    int32_t head = 0;
    int32_t tail = 1;

    queue[0] = side * y + x;
    reinterpret_cast<VoidPairSlot>(VTableSlot(this, 2))(this, x, y);

    do {
        const int32_t cur = queue[head];
        head = (head + 1) & 0x1FF;

        for (int32_t dir = 0; dir < 6; ++dir) {
            int32_t cand = 0;
            switch (dir) {
            case 0: {
                const int32_t t = cur - side - 1;
                if (t >= 0)
                    cand = t;
                break;
            }
            case 1: {
                const int32_t t = cur - side;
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
                if (t < count)
                    cand = t;
                break;
            }
            case 4: {
                const int32_t t = cur + side;
                if (t < count)
                    cand = t;
                break;
            }
            default: {
                const int32_t t = cur + side + 1;
                if (t < count)
                    cand = t;
                break;
            }
            }

            const int32_t nx = cand % side;
            const int32_t ny = cand / side;
            if (Grid->Get(nx - OriginX, ny - OriginY) == 0) {
                queue[tail] = cand;
                tail = (tail + 1) & 0x1FF;
                reinterpret_cast<VoidPairSlot>(VTableSlot(this, 2))(this, nx, ny);
            }
        }
    } while (head != tail);
}

/* 0x1A801620 (thiscall, plain ret): mov eax,ecx; mov [eax],0x1A808078; ret. Returns this in eax, as the listing does. */
MapGenDiamond *MapGenDiamond::SetVTableOnly()
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A808078u));
    return this;
}

} /* namespace mapgenerator */
} /* namespace engine */

/* ---- thunks: original calling convention and ret N ---- */

engine::mapgenerator::MapGenDiamond *CC_THISCALL MapGenHook_MapGenDiamond_Construct(engine::mapgenerator::MapGenDiamond *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid)
{
    return self->Construct(left, top, right, bottom, paintValue, margin, side, grid);
}

void CC_THISCALL MapGenHook_MapGenDiamond_MarkCell(engine::mapgenerator::MapGenDiamond *self, int32_t x, int32_t y)
{
    self->MarkCell(x, y);
}

void CC_THISCALL MapGenHook_MapGenDiamond_DrawEdges(engine::mapgenerator::MapGenDiamond *self)
{
    self->DrawEdges();
}

void CC_THISCALL MapGenHook_MapGenDiamond_Flood(engine::mapgenerator::MapGenDiamond *self, int32_t x, int32_t y)
{
    self->Flood(x, y);
}

engine::mapgenerator::MapGenDiamond *CC_THISCALL MapGenHook_MapGenDiamond_SetVTableOnly(engine::mapgenerator::MapGenDiamond *self)
{
    return self->SetVTableOnly();
}
