/**
 * @file CWalking_Scan.cpp
 * @brief CWalkingBase::Scan (0x524700, slot 4 of the base vtable; CWalkingNormal and CWalkingWorker keep it, Catapult and Ship have their own)
 * @details
 *   the neighbour scan: the six neighbours are classed by slots 5 and 6 and the flag byte 0x681E04, then the default choice (DEFAULT, 0x5249E7: the second ring and a weighted pick with one generator draw) or the candidate path (the target at +0x1C is kept, or a spiral of 466 cells is searched; the direction comes from HexDirection). The bug of row 135 is kept. Checked: the save `1-walk-test` loaded (`loadsave.ps1 -Save 1-walk-test`, Normal walkers only): the scan runs about 100 times per second of play (a temporary probe); seed traces identical with the scan on and left out (5 of 5 lines, ticks 600 to 640); a mutation of the returned direction changes the trace from tick 610 on. Not counted: which of the branches (DEFAULT, candidate path, the spiral) run in the save; only the calls were counted.
 */

/*
 * game/movement/CWalking_Scan.cpp - CWalkingBase::Scan (0x524700, thiscall, two arguments: pos, b; ret 8). Slot 4 of the
 * base vtable (0x5F937C); CWalkingNormal and CWalkingWorker keep this function, Catapult (0x525170) and Ship (0x5254D0)
 * have their own.
 *
 * What it does (from the listing; the names are by use):
 *  - classes the six neighbours of the position: 0 when the slot 5 test (CellFlagClear) or the slot 6 test (CellClosed)
 *    fails, 1 when both pass and the cell's flag byte (0x681E04) is 7 or more, 4 when both pass and it is below 7.
 *  - then either the default choice (DEFAULT below) or the candidate path: the walker's target (+0x1C) is kept when it is
 *    still a valid cell with the same record value as the walker's cell, otherwise a spiral of 466 cells around the
 *    position is searched for a cell with the same record value.
 *  - the candidate path picks the direction of the target (HexDirection) and returns it when its class is positive.
 *
 * The walker's fields used: +0x0C the direction chosen by DEFAULT (a dword), +0x1C the target (a packed position, or -1),
 * +0x30 the state flags (0x20000: the target is kept). The fields +0x1C and +0x30 have no names in CWalking.hpp because
 * the registry uses +0x1C as two words; the scan uses the dword.
 *
 * Bugs of the original kept: the RNG draws of the two branches (0x52498B and 0x524B59) are kept, the first one is a draw
 * whose result changes nothing but the generator's state; the flag 0x20000 branch of DEFAULT compares against 2, which
 * the classes never hold, so that branch is dead in practice (kept as written).
 */
#include "game/Landscape.hpp"
#include "s4.h"
#include "util/HexDistance.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/WalkTables.hpp"

namespace game {
namespace movement {

#define SCAN_NEAR         ((const int *)0x00681E20)     /* the six offsets of the neighbours of a cell */
#define SCAN_RING2        ((const int *)0x00681E58)     /* the offsets of the second ring: dwords at byte offsets 0x1C to 0x48 */
#define SCAN_BLOCK_FLAGS  (*(uint8_t **)0x00681E04)     /* the flag byte of each cell; its low 3 bits: 7 = blocked for a walker */
#define SCAN_CELL_LIMIT   (*(int *)0x006829AC)          /* the count of cells: a second-ring cell at or above it is not checked */
#define SCAN_SPIRAL_BEGIN 0x005F8131u                   /* the spiral: 466 entries of 4 bytes, dx at -1 and dy at +0 (signed) */
#define SCAN_SPIRAL_END   0x005F8C75u
#define SCAN_RNG_OBJECT   (*(uint8_t **)0x00A32A04)     /* the game's generator: seed dword at +0x4C, counter dword at +0x50 */
#define SCAN_FLAG_KEEP    0x20000                       /* +0x30: the target is kept (set by a choice, cleared by a miss) */

/* the walker's target dword at +0x1C (a packed position or -1) */
static int &ScanTarget(CWalking *w)
{
    return *(int *)((uint8_t *)w + 0x1C);
}

/* the walker's direction dword at +0x0C (set by the choice of DEFAULT) */
static int &ScanDirection(CWalking *w)
{
    return *(int *)((uint8_t *)w + 0x0C);
}

/* the virtual slots of the walker (the subclasses override them): 5 CellFlagClear, 6 CellClosed, 7 RecordValue */
static int SlotFlagClear(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 5))(w, cell);
}

static int SlotClosed(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 6))(w, cell);
}

static int SlotRecord(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 7))(w, cell);
}

/* the low 3 bits of a cell's flag byte */
static int BlockBits(int cell)
{
    return SCAN_BLOCK_FLAGS[cell] & 7;
}

/* one draw of the game's generator: the counter (+0x50) goes up and the seed (+0x4C) takes the step seed * 0x6C078965 + 1;
   returns the new seed */
static uint32_t ScanDraw()
{
    uint8_t *gen = SCAN_RNG_OBJECT;
    *(int *)(gen + 0x50) += 1;
    uint32_t seed = *(uint32_t *)(gen + 0x4C) * 0x6C078965u + 1u;
    *(uint32_t *)(gen + 0x4C) = seed;
    return seed;
}

/* 0x5249E7: the default choice, reached when the neighbour counts or the position's own cell do not allow the candidate
   path. cls: the six classes plus the copy of cls[0] at [6]; nC4 and nC1: the counts of class 4 and of classes 1 and 4;
   nB: the count of neighbours that failed slot 6 (the listing's [esp+0x14]); cell0: the position's cell. */
static int ScanDefault(CWalking *w, int *cls, int nC4, int nC1, int nB, int b, int cell0)
{
    ScanTarget(w) = -1;                                   /* 0x5249EA */
    int flags = w->stateFlags;

    if ((flags & SCAN_FLAG_KEEP) != 0) {                  /* 0x5249F1: the previous direction stays when its class pair is 2 */
        int dir = ScanDirection(w);
        if (dir >= 0 && dir <= 5) {
            int first = dir == 0 ? 6 : dir;               /* the ring index before dir, 0 meaning 5 */
            if (cls[first - 1] == 2 && cls[dir] == 2 && cls[dir + 1] == 2) {
                w->stateFlags = flags & ~SCAN_FLAG_KEEP;  /* 0x524A1C */
                return dir;
            }
        }
    }

    if (nC1 < 1) {                                        /* 0x524A2F */
        w->stateFlags = flags & ~SCAN_FLAG_KEEP;          /* 0x524B91 */
        return 8;
    }
    /* the second ring is read when the bit 28 of the argument is set or nB is at least 1 */
    int bit28 = (b >> 28) & 1;
    if (bit28 == 0 && nB < 1) {                           /* 0x524A49 */
        w->stateFlags = flags & ~SCAN_FLAG_KEEP;
        return 8;
    }

    /* the twelve second-ring cells: 2 when passable with flags below 7, 1 when passable with flags 7 or more, 0 otherwise.
       gbuf[0] and gbuf[13] are the ring copies of g[11] and g[0] (the listing's [esp+0x40] and [esp+0x74]). */
    int gbuf[14];
    int *g = gbuf + 1;
    for (int k = 0; k < 12; k++) {                        /* 0x524A57 */
        int c = SCAN_RING2[7 + k] + cell0;                /* byte offset 0x1C + 4k */
        g[k] = 0;
        if ((unsigned)c < (unsigned)SCAN_CELL_LIMIT && SlotFlagClear(w, c) != 0 && SlotClosed(w, c) != 0)
            g[k] = BlockBits(c) < 7 ? 2 : 1;
    }
    gbuf[0] = g[11];                                      /* 0x524AC6 */
    gbuf[13] = g[0];                                      /* 0x524ACA */

    /* 0x524ABE: the class-1 entries are cleared when nC4 is below nC1 and at least 3 */
    if (nC4 < nC1 && nC4 >= 3) {
        for (int i = 0; i < 7; i++)
            if (cls[i] == 1)
                cls[i] = 0;
    }

    /* 0x524B03: the six classes are weighted by the second ring and by their neighbours (the ring: cls[6] is cls[0]) */
    int prev = cls[5];
    for (int k = 0; k < 6; k++) {
        int cur = cls[k];
        int sum = g[2 * k - 1] + g[2 * k + 1] + 2 * cur + cls[k + 1] + prev + g[2 * k];
        prev = cur;
        cls[k] = sum * cur;
    }

    /* 0x524B3A: running sum of the positive classes, in place */
    int total = 0;
    for (int k = 0; k < 6; k++) {
        if (cls[k] > 0) {
            total += cls[k];
            cls[k] = total;
        }
    }

    unsigned pick = (unsigned)total;
    if (total > 0) {                                      /* 0x524B59: one draw picks a class by weight */
        uint32_t seed = ScanDraw();
        pick = (seed >> 16) % (uint32_t)total;
    }
    for (int k = 0; k < 6; k++) {                         /* 0x524B7E */
        if ((int)pick < cls[k]) {                         /* 0x524BA7 */
            w->stateFlags = flags | SCAN_FLAG_KEEP;
            ScanDirection(w) = k;
            return k;
        }
    }
    w->stateFlags = flags & ~SCAN_FLAG_KEEP;              /* 0x524B91 */
    return 8;
}

/* 0x524700 (thiscall, two arguments: pos, b; ret 8) */
int CWalking::Scan(game::MapPosition pos, int b)
{
    const int W = game::Landscape::Get().Size();
    game::MapPosition at(pos);
    int x0 = at.FineX();
    int y0 = at.FineY();                                  /* signed: the original's sar */
    int cell0 = y0 * W + x0;

    /* the six neighbours (0x524738 to 0x5247C3) */
    int cls[7];
    int nA = 0;                                           /* slot 5 failed (the listing's [esp+0x18]) */
    int nB = 0;                                           /* slot 6 failed (the listing's [esp+0x14]) */
    int nC1 = 0;                                          /* classes 1 and 4 ([esp+0x10]) */
    int nC4 = 0;                                          /* class 4 ([esp+0x20]) */
    for (int i = 0; i < 6; i++) {
        int n = cell0 + SCAN_NEAR[i];
        if (SlotFlagClear(this, n) == 0) {
            cls[i] = 0;
            nA++;
        } else if (SlotClosed(this, n) == 0) {
            cls[i] = 0;
            nB++;
        } else if (BlockBits(n) >= 7) {
            cls[i] = 1;
            nC1++;
        } else {
            cls[i] = 4;
            nC1++;
            nC4++;
        }
    }
    cls[6] = cls[0];

    /* 0x5247C9 to 0x5247EA: the neighbour counts that send the call to DEFAULT */
    if (nB != 0 && (nA != 0 || nB > 2))
        return ScanDefault(this, cls, nC4, nC1, nB, b, cell0);
    /* 0x5247F2 to 0x524800: the position's own cell must have the blocked flags */
    if (BlockBits(cell0) != 7)
        return ScanDefault(this, cls, nC4, nC1, nB, b, cell0);

    /* 0x524806: the candidate path */
    int curRec = SlotRecord(this, cell0);
    int flags = stateFlags;
    if ((flags & SCAN_FLAG_KEEP) == 0)                    /* 0x52482F */
        ScanTarget(this) = -1;
    stateFlags = flags & ~SCAN_FLAG_KEEP;

    /* 0x524842: the target is kept when it is a valid cell with the walker's record value and its flags are not 7 */
    int cand = ScanTarget(this);
    int cy = cand >> 16;
    int cx = cand & 0xFFFF;
    bool keep = false;
    if ((unsigned)cy < (unsigned)W && (unsigned)cx < (unsigned)W) {
        int c = cy * W + cx;
        int rec = SlotRecord(this, c);
        keep = BlockBits(c) != 7 && rec > 0 && rec == curRec;
    }
    if (!keep)
        ScanTarget(this) = -1;                            /* 0x524894 */

    /* 0x524897: no target yet: search the spiral for a cell with the same record value and flags below 7 */
    if (ScanTarget(this) < 0) {
        bool found = false;
        for (uint32_t a = SCAN_SPIRAL_BEGIN; a < SCAN_SPIRAL_END; a += 4) {   /* 0x5248B3 */
            const int8_t *p = (const int8_t *)(uintptr_t)a;
            int ny = (int)p[0] + y0;
            int nx = (int)p[-1] + x0;
            if ((unsigned)ny >= (unsigned)W || (unsigned)nx >= (unsigned)W)
                continue;
            int c = ny * W + nx;
            if (SlotRecord(this, c) != curRec)
                continue;
            if (SlotClosed(this, c) == 0)
                continue;
            if (BlockBits(c) >= 7)
                continue;
            ScanTarget(this) = (ny << 16) + nx;           /* 0x524938 */
            found = true;
            break;
        }
        if (!found)
            return 8;                                     /* 0x52492D */
    }

    /* 0x524943: the direction of the target from the position and the choice among the classes */
    int tgt = ScanTarget(this);
    int tx = tgt & 0xFFFF;
    int ty = tgt >> 16;
    int dir = util::HexDirection(tx - x0, ty - y0);
    int prevIdx = dir == 0 ? 5 : dir - 1;                 /* the ring index before dir */
    int idx;
    if (cls[dir] < cls[prevIdx]) {                        /* 0x524981 */
        ScanDraw();                                       /* 0x52498B: the draw of the listing (its result changes nothing) */
        idx = prevIdx;
    } else {
        idx = dir;
    }
    if (cls[idx] > 0)                                     /* 0x5249BD */
        return idx;
    ScanTarget(this) = -1;                                /* 0x5249C0 */
    return 8;
}

}
}

int CC_THISCALL S4R_CWalkingBase_Scan(game::movement::CWalking *self, int pos, int b)
{
    return self->Scan(game::MapPosition(pos), b);
}
