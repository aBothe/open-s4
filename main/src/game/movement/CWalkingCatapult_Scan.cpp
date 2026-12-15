/**
 * @file CWalkingCatapult_Scan.cpp
 * @brief CWalkingCatapult::Scan (0x525170, slot 4 of the catapult vtable 0x5F9460)
 * @details
 *   the catapult's neighbour scan: an interior check, the candidate (own cell or a neighbour with bit 8 and flags 7 or more), the target kept or a spiral search (second ring of 18 cells), the direction by HexDirection and the slot 5 test of that neighbour. Checked: the catapult save `1-walk-catapult-test` replayed with a click recording (left click selects, two right clicks order moves) and screenshots every 0.5 s; the catapult moves to the same end cell as the unmodified game. The seed trace does not change (no random draw in this function). Not counted: which branches run.
 */

/*
 * game/movement/CWalkingCatapult_Scan.cpp - CWalkingCatapult::Scan (0x525170, thiscall, two arguments: pos, b; ret 8;
 * slot 4 of the catapult vtable 0x5F9460). The catapult's own neighbour scan (the base's 0x524700 is not used by it).
 *
 * From the listing (the names are by use):
 *  - the position must be inside the map (x and y in 1 to W-2), else the call returns 8 and the target (+0x1C) is unchanged.
 *  - a candidate exists when the position's own cell has flags 7 or more, or when one of the six neighbours has bit 8 of
 *    the byte at 0x681CF0 set and flags 7 or more; otherwise the target becomes -1 and the call returns 8.
 *  - the candidate path (as the base's): the target (+0x1C) is kept when it is a valid cell with the position's record value
 *    and flags below 7; otherwise a spiral of 466 cells is searched for a cell with the same record value, flags below 7,
 *    CellClosed (slot 6) true, and the second ring free of cells with bit 8 set and flags 7 or more (18 cells).
 *  - the direction of the target from HexDirection; the call returns that direction when the neighbour in it passes
 *    CellFlagClear (slot 5), else 8.
 *
 * The target (+0x1C) and the flags (+0x30, bit 0x20000) are used as in CWalkingBase::Scan (CWalking_Scan.cpp).
 */
#include "game/Landscape.hpp"
#include "s4.h"
#include "util/HexDistance.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/WalkTables.hpp"

namespace game {
namespace movement {

#define CAT_NEAR         ((const int *)0x00681E20)     /* the six neighbour offsets of a cell */
#define CAT_RING2        ((const int *)0x00681E58)     /* the second ring: entries 1 to 18 (dword at byte offset 4k) */
#define CAT_FLAGS_681E04 (*(uint8_t **)0x00681E04)     /* the flag byte of each cell (low 3 bits: 7 = blocked) */
#define CAT_BIT8_681CF0  (*(uint8_t **)0x00681CF0)     /* the cell byte whose bit 8 marks a cell for the catapult */
#define CAT_SPIRAL_BEGIN 0x005F8131u                   /* the spiral: 466 entries of 4 bytes, dx at -1 and dy at 0 */
#define CAT_SPIRAL_END   0x005F8C75u
#define CAT_DIRECTION    ((const int *)0x005F7F68)     /* per direction (stride 8): dx at 2 * dir, dy at 2 * dir + 1 */
#define CAT_FLAG_KEEP    0x20000                       /* +0x30: the target is kept */

namespace {

/* the walker's target dword at +0x1C (a packed position or -1) */
int &CatTarget(CWalking *w)
{
    return *(int *)((uint8_t *)w + 0x1C);
}

/* the virtual slots of the walker: 5 CellFlagClear, 6 CellClosed, 7 RecordValue */
int CatSlotFlagClear(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 5))(w, cell);
}

int CatSlotClosed(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 6))(w, cell);
}

int CatSlotRecord(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 7))(w, cell);
}

int CatBlockBits(int cell)
{
    return CAT_FLAGS_681E04[cell] & 7;
}

} /* namespace */

/* 0x525170 (thiscall, two arguments: pos, b; ret 8). The argument b is never read by the original. */
int CWalkingCatapult::Scan(CWalking *self, int pos, int b)
{
    (void)b;
    const int W = game::Landscape::Get().Size();
    game::MapPosition at(pos);
    int x0 = at.FineX();
    int y0 = at.FineY();

    /* 0x525175 to 0x5251A8: the position must be inside the map (x and y from 1 to W - 2) */
    if (!((unsigned)(y0 - 1) < (unsigned)(W - 2) && (unsigned)(x0 - 1) < (unsigned)(W - 2)))
        return 8;

    int cell0 = y0 * W + x0;

    /* 0x5251AA to 0x5251F4: a candidate is the position's own cell (flags 7 or more) or a neighbour with bit 8 set
       and flags 7 or more */
    bool candidate = CatBlockBits(cell0) >= 7;
    if (!candidate) {
        for (int k = 0; k < 6; k++) {
            int c = CAT_NEAR[k] + cell0;
            if ((CAT_BIT8_681CF0[c] & 8) != 0 && CatBlockBits(c) >= 7) {
                candidate = true;
                break;
            }
        }
    }
    if (!candidate) {
        CatTarget(self) = -1;                          /* 0x5251F6 */
        return 8;
    }

    /* 0x52520C: the candidate path (the record value of the position's own cell) */
    int rec0 = CatSlotRecord(self, cell0);
    int flags = self->stateFlags;
    if ((flags & CAT_FLAG_KEEP) == 0)                  /* 0x525220 */
        CatTarget(self) = -1;
    self->stateFlags = flags & ~CAT_FLAG_KEEP;         /* 0x52522E */

    /* 0x525231 to 0x525285: the target is kept when it is a valid cell, has the record value rec0, and its flags are below 7 */
    int cand = CatTarget(self);
    int cy = cand >> 16;
    int cx = cand & 0xFFFF;
    bool keep = false;
    if ((unsigned)cy < (unsigned)W && (unsigned)cx < (unsigned)W) {
        int c = cy * W + cx;
        int rec = CatSlotRecord(self, c);
        keep = CatBlockBits(c) != 7 && rec > 0 && rec == rec0;
    }
    if (!keep)
        CatTarget(self) = -1;                          /* 0x525285 */

    /* 0x52528C: no target: the spiral search */
    if (CatTarget(self) < 0) {
        bool found = false;
        for (uint32_t a = CAT_SPIRAL_BEGIN; a < CAT_SPIRAL_END; a += 4) {   /* 0x525297 */
            const int8_t *p = (const int8_t *)(uintptr_t)a;
            int ny = (int)p[0] + y0;
            int nx = (int)p[-1] + x0;
            if ((unsigned)ny >= (unsigned)W || (unsigned)nx >= (unsigned)W)
                continue;
            int c = ny * W + nx;
            if (CatSlotRecord(self, c) != rec0)
                continue;
            if (CatBlockBits(c) >= 7)
                continue;
            if (CatSlotClosed(self, c) == 0)
                continue;
            /* 0x5252F2: the second ring: a cell with bit 8 set must have flags below 7 (entries 1 to 18) */
            bool ringOk = true;
            for (int k = 1; k <= 18; k++) {
                int d = CAT_RING2[k] + c;
                if ((CAT_BIT8_681CF0[d] & 8) != 0 && CatBlockBits(d) >= 7) {
                    ringOk = false;
                    break;
                }
            }
            if (!ringOk)
                continue;
            CatTarget(self) = (ny << 16) + nx;         /* 0x52534F */
            found = true;
            break;
        }
        if (!found)
            return 8;                                  /* 0x5251FD: the target is not changed */
    }

    /* 0x525367: the direction of the target, and the neighbour in that direction */
    int tgt = CatTarget(self);
    int dir = static_cast<int>(util::HexDirection((tgt & 0xFFFF) - x0, (tgt >> 16) - y0));   /* 0x52537A */
    int dirCell = (y0 + CAT_DIRECTION[2 * dir + 1]) * W + CAT_DIRECTION[2 * dir] + x0;   /* 0x525386 */
    if (CatSlotFlagClear(self, dirCell) != 0)          /* 0x5253A4 */
        return dir;
    return 8;                                          /* 0x5253AB */
}

}
}

int CC_THISCALL S4R_CWalkingCatapult_Scan(game::movement::CWalking *self, int pos, int b)
{
    return game::movement::CWalkingCatapult::Scan(self, pos, b);
}
