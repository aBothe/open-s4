/**
 * @file CWalkingShip_Scan.cpp
 * @brief CWalkingShip::Scan (0x5254D0, slot 4 of the ship vtable 0x5F94AC)
 * @details
 *   the ship's neighbour scan: six neighbours by the ship word (blocked, class, bit 11), the own cell's bit 12, the minimum and maximum classes, a candidate path (target, spiral of 466 cells), the direction and slot 5, and the choice (running numbers and one generator draw). Bug of the original kept: the keep test reads the own cell's bit 12 again, so the target is always reset; and the choice divides by a total that can be 0 (the rebuild returns 8 there, the original raises a divide error). Checked: the save 1-walk-test with the scan on and left out: seed traces identical (8 of 8 lines). Only the early exits run in the save and in the Viking boat test (counted: every call returns 8 before the candidate, the direction or the choice); a mutated direction result therefore did not change the trace. The candidate, direction and choice branches are NOT verified by any test.
 */

/*
 * game/movement/ship/CWalkingShip_Scan.cpp - CWalkingShip::Scan (0x5254D0, thiscall, two arguments: pos, b; ret 8; slot 4 of the
 * ship vtable 0x5F94AC). The ship's neighbour scan. The listing runs from 0x5254D0 to the ret 8 at 0x5257ED.
 *
 * From the listing (the names are by use):
 *  - each of the six neighbours reads the ship word of its cell (0xA094C8): a neighbour with bit 8 or 9 set is blocked
 *    (class 11, counted); otherwise its class is bits 4 to 7 of the word, and the minimum, the maximum and the count of
 *    bit 11 over the neighbours are kept (the minimum starts at 10, the maximum at 0).
 *  - the walker's own cell must have bit 12 set and fewer than 6 of (blocked + bit 11) neighbours, else the target is -1.
 *    With a minimum below the maximum (and a maximum above 0) the call goes to the choice (flag A).
 *  - candidate path: the target (+0x1C) is kept when it is valid and the test of the walker's own cell's bit 12 passes
 *    (in the listing that test reads the own cell again, so the keep never happens: kept as written); otherwise a
 *    spiral of 466 cells is searched for a cell with the record value of the own cell, a word without bit 12, and a
 *    class 0 to 5 or 11 (v == 0, or 10 - v == -1, or 10 - v > 4 in the listing's order).
 *  - the direction of the target (HexDirection): the call returns the direction and sets flag 0x20000 when the neighbour
 *    in that direction passes slot 5; otherwise the choice: the neighbours whose class is the minimum get running
 *    numbers, the others -1, one draw of the game's generator picks the first number above it.
 *
 * Bug of the original kept: the keep test reads the own cell's bit 12 again, which is set on that path, so the target
 * is always reset (the kept target never happens). And the choice divides by the running total, which is 0 when no
 * class equals the minimum; the listing then raises a divide error, the rebuild returns 8 instead (see the comment there).
 */
#include "game/Landscape.hpp"
#include "s4.h"
#include "util/HexDistance.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/ship/CWalkingShip.hpp"
#include "game/movement/WalkTables.hpp"

namespace game {
namespace movement {
namespace ship {

#define SHIP_NEAR         ((const int *)0x00681E20)     /* the six neighbour offsets of a cell */
#define SHIP_WORD         (*(uint16_t **)0x00A094C8)    /* the ship word of each cell */
#define SHIP_SPIRAL_BEGIN 0x005F8131u                   /* the spiral: 466 entries of 4 bytes, dx at -1 and dy at 0 */
#define SHIP_SPIRAL_END   0x005F8C75u
#define SHIP_DIRECTION    ((const int *)0x005F7F68)     /* per direction (stride 8): dx at 2 * dir, dy at 2 * dir + 1 */
#define SHIP_FLAG_KEEP    0x20000                       /* +0x30: the target is kept */
#define SHIP_RNG_OBJECT   (*(uint8_t **)0x00A32A04)     /* the game's generator: seed +0x4C, counter +0x50 */

namespace {

int &ShipTarget(CWalking *w)
{
    return *(int *)((uint8_t *)w + 0x1C);
}

int ShipSlotFlagClear(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 5))(w, cell);
}

int ShipSlotClosed(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 6))(w, cell);
}

int ShipSlotRecord(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 7))(w, cell);
}

/* one draw of the game's generator (counter +0x50 up, seed +0x4C takes the LCG step); returns the new seed */
uint32_t ShipDraw()
{
    uint8_t *gen = SHIP_RNG_OBJECT;
    *(int *)(gen + 0x50) += 1;
    uint32_t seed = *(uint32_t *)(gen + 0x4C) * 0x6C078965u + 1u;
    *(uint32_t *)(gen + 0x4C) = seed;
    return seed;
}

/* 0x52575C to 0x5257D8: the choice. cls: the six classes and the copy of cls[0] at [6]; mn: the minimum class.
   The entries equal to mn get running numbers (each adds 1, plus 1 when the next entry is 0 and when the previous
   entry was also a minimum); the others get -1. One draw of the generator gives r = (seed >> 16) % total, and the
   first entry above r is the direction; none gives 8 with the target at -1. */
int ShipChoice(CWalking *self, int *cls, int mn)
{
    int prevFlag = cls[5] == mn ? 1 : 0;                  /* 0x525778: the flag of the previous entry */
    int running = 0;                                      /* esi */
    for (int k = 0; k < 6; k++) {                         /* 0x525780 */
        if (cls[k] == mn) {
            int add = (cls[k + 1] == 0 ? 1 : 0) + prevFlag;
            running = running + add + 1;
            cls[k] = running;
        } else {
            cls[k] = -1;
            prevFlag = 0;
        }
    }
    uint32_t seed = ShipDraw();
    if (running <= 0) {
        /* the listing divides by the running total here (a divide error when it is 0); the rebuild does not raise it */
        ShipTarget(self) = -1;
        return 8;
    }
    uint32_t r = (seed >> 16) % (uint32_t)running;        /* 0x5257C9: div esi */
    for (int k = 0; k < 6; k++) {                         /* 0x5257CD */
        if ((int)r < cls[k])
            return k;
    }
    ShipTarget(self) = -1;                                /* 0x5257DA */
    return 8;
}

} /* namespace */

/* 0x5254D0 (thiscall, two arguments: pos, b; ret 8). The argument b is not read by the listing. */
int CWalkingShip::Scan(CWalking *self, int pos, int b)
{
    (void)b;
    const int W = game::Landscape::Get().Size();
    game::MapPosition at(pos);
    int y0 = at.FineY();                                  /* signed: the original's sar */
    int x0 = at.FineX();
    int cell0 = y0 * W + x0;

    /* 0x525511 to 0x525575: the six neighbours */
    int cls[7];
    int blocked = 0;                                      /* [esp+0x1C] */
    int bit11 = 0;                                        /* [esp+0x20] */
    int minV = 10;                                        /* [esp+0x14] */
    int maxV = 0;                                         /* [esp+0x18] */
    for (int k = 0; k < 6; k++) {
        int n = SHIP_NEAR[k] + cell0;
        int w = SHIP_WORD[n];
        if ((w & 0x300) != 0) {                           /* test ah, 3: bit 8 or 9 */
            cls[k] = 11;
            blocked++;
        } else {
            bit11 += (w >> 11) & 1;
            int v = (w >> 4) & 0xF;
            if (v < minV)
                minV = v;
            cls[k] = v;
            if (v > maxV)
                maxV = v;
        }
    }
    cls[6] = cls[0];                                      /* 0x525577: the ring copy */

    /* 0x525583 to 0x5255A2: with a minimum below the maximum (and a maximum above 0) the call goes to the choice */
    if (minV < maxV && maxV > 0) {
        ShipTarget(self) = -1;                            /* 0x52559B */
        return ShipChoice(self, cls, minV);
    }
    /* 0x5255A7: the own cell must have bit 12, else no target and no choice */
    if ((SHIP_WORD[cell0] & 0x1000) == 0) {
        ShipTarget(self) = -1;                            /* 0x5255CC, then 0x5257DA */
        return 8;
    }
    /* 0x5255B4: fewer than 6 of (blocked + bit 11) neighbours, else no target and no choice */
    if (blocked + bit11 >= 6) {
        ShipTarget(self) = -1;
        return 8;
    }

    /* 0x5255D8: the candidate path (flag B is 1 here) */
    int rec0 = ShipSlotRecord(self, cell0);
    int flags = self->stateFlags;
    if ((flags & SHIP_FLAG_KEEP) == 0)                    /* 0x5255E8 */
        ShipTarget(self) = -1;
    self->stateFlags = flags & ~SHIP_FLAG_KEEP;

    int cand = ShipTarget(self);
    int cy = cand >> 16;
    int cx = cand & 0xFFFF;
    bool keep = false;
    if ((unsigned)cy < (unsigned)W && (unsigned)cx < (unsigned)W) {   /* 0x525601 */
        int c = cy * W + cx;
        int rec = ShipSlotRecord(self, c);
        /* the own cell's bit 12 (read again from cell0 by the listing; set on this path, so keep never happens) */
        keep = (SHIP_WORD[cell0] & 0x1000) == 0 && rec > 0 && rec == rec0;
    }
    if (!keep)
        ShipTarget(self) = -1;                            /* 0x525650 */

    /* 0x525657: the spiral search when there is no target */
    if (ShipTarget(self) < 0) {
        bool found = false;
        for (uint32_t a = SHIP_SPIRAL_BEGIN; a < SHIP_SPIRAL_END; a += 4) {   /* 0x525662 */
            const int8_t *p = (const int8_t *)(uintptr_t)a;
            int nx = (int)p[-1] + x0;
            int ny = (int)p[0] + y0;
            if ((unsigned)ny >= (unsigned)W || (unsigned)nx >= (unsigned)W)
                continue;
            int c = ny * W + nx;
            if (ShipSlotRecord(self, c) != rec0)
                continue;
            int w = SHIP_WORD[c];
            if ((w & 0x1000) != 0)                        /* test ah, 0x10 */
                continue;
            int v = w & 0xF;
            bool ok;
            if (v == 0) {
                ok = true;
            } else {
                int e = 10 - v;                           /* 0x5256B5 */
                ok = (e == -1) || (e > 4);
            }
            if (!ok)
                continue;
            ShipTarget(self) = (ny << 16) + nx;           /* 0x5256F4 */
            found = true;
            break;
        }
        if (!found)
            return 8;                                     /* 0x5257E1: the target stays -1 */
    }

    /* 0x5256FC: the direction of the target; the neighbour in that direction passes slot 5 */
    int tgt = ShipTarget(self);
    int dir = util::HexDirection((tgt & 0xFFFF) - x0, (tgt >> 16) - y0);
    int dirCell = (y0 + SHIP_DIRECTION[2 * dir + 1]) * W + SHIP_DIRECTION[2 * dir] + x0;
    if (ShipSlotFlagClear(self, dirCell) != 0) {          /* 0x52573E */
        self->stateFlags |= SHIP_FLAG_KEEP;               /* 0x525749 */
        return dir;
    }
    /* 0x52575C: flag B is 1 on this path, so the choice follows */
    return ShipChoice(self, cls, minV);
}

}
}
}

int CC_THISCALL S4R_CWalkingShip_Scan(game::movement::CWalking *self, int pos, int b)
{
    return game::movement::ship::CWalkingShip::Scan(self, pos, b);
}
