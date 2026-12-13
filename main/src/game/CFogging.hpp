/* game/CFogging.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CFogging: the fog of war of the local player (the object at 0x66063C, vtable 0x5F7DEC). The savegame writes it
 * as "FOG". Only the fields and methods that are rebuilt are named here. */
#ifndef S4R_CFOGGING_HPP
#define S4R_CFOGGING_HPP

#include "msvc6.h"

/* CFogging.cpp */

namespace game {

/* One map cell of the fog grid (four bytes). Only the state byte is read by the cell test.
 *
 * The game's fog has three visibility states: fogged, unfogged and revealed. The team's ecosector is normally
 * revealed (some magic powers reveal more). A revealed cell outside the ecosector can become unfogged again when a
 * team entity moves past it. The mapping of the 3-bit levels to these states is NOT verified yet; the cell test
 * only shows that a level below 3 counts as visible. */
struct FogCell {
    uint8_t pad[3];
    uint8_t state;           /* +3: bits 0-2 = primaryLevel, bits 3-5 = secondaryLevel; a cell is visible when the
                                level picked by the rule is below 3 */
};
static_assert(sizeof(FogCell) == 4, "FogCell size");
static_assert(offsetof(FogCell, state) == 3, "FogCell::state");

/* The fog rule of CFogging::ruleMode. */
enum FogRule {
    FogRuleNone = 0,         /* 0 and every value from 3 on: all cells with a grid are visible */
    FogRuleSwitchOnCounter = 1, /* the secondary level applies once switchCounter reaches 15 */
    FogRuleSwitchOnRow = 2,  /* the secondary level applies to rows below switchRow */
};

struct CFogging {
    static CFogging *&Current() { return GAME_VAR(CFogging *, 0x0066063C); } /* the pointer at 0x66063C */

    void     *vtable;        /* +0x00 */
    uint8_t   unknownFlag04; /* +0x04: cleared by Reset (meaning not known) */
    uint8_t   pad05[3];
    FogCell  *cells;         /* +0x08: the fog grid, cellWidth x cellWidth cells. Reset clears it; with no grid no
                                cell is visible (IsCellVisible returns false) */
    uint8_t  *cellLevels;    /* +0x0C: a byte per cell, same layout as FogCell::state (bits 0-2 and 3-5). The
                                update (0x51ACD0) copies it into the grid: grid bits 0-2 = bits 3-5 of this byte,
                                grid bits 3-5 = bits 3-5 of this byte, grid bits 6-7 kept. Reset clears it. */
    int       ruleMode;      /* +0x10: the fog rule of IsCellVisible (FogRule) */
    int       unknown14;     /* +0x14: cleared by Reset (meaning not known) */
    char      pad18[0x1C - 0x18];
    int       switchCounter; /* +0x1C: FogRuleSwitchOnCounter switches to the secondary level at 15 */
    char      pad20[0x24 - 0x20];
    int       switchRow;     /* +0x24: FogRuleSwitchOnRow uses the secondary level below this row */
    void     *heapBlock28;   /* +0x28: heap block (freed by Reset) */
    void     *heapBlock2C;   /* +0x2C: heap block (freed by Reset) */
    char      pad30[0x4C - 0x30];
    uint8_t   unknownFlag4C; /* +0x4C: cleared by Reset (meaning not known) */
    uint8_t   unknownFlag4D; /* +0x4D: cleared by Reset (meaning not known) */
    uint8_t   unknownFlag4E; /* +0x4E: cleared by Reset (meaning not known) */

    /* 0x51ad90 (ret 0): clears the state, frees the two heap blocks (the game's free, 0x5AFEF6) and the flags */
    void Reset();
    /* 0x51b630 (ret 8): whether the cell (x, y) is visible for the local player. The grid is cellWidth cells wide
       (the width at 0x6829A8, see CFogging.cpp). */
    bool IsCellVisible(int x, int y);
};
static_assert(offsetof(CFogging, cells) == 0x08, "CFogging::cells");
static_assert(offsetof(CFogging, ruleMode) == 0x10, "CFogging::ruleMode");
static_assert(offsetof(CFogging, unknown14) == 0x14, "CFogging::unknown14");
static_assert(offsetof(CFogging, switchCounter) == 0x1C, "CFogging::switchCounter");
static_assert(offsetof(CFogging, switchRow) == 0x24, "CFogging::switchRow");
static_assert(offsetof(CFogging, heapBlock28) == 0x28, "CFogging::heapBlock28");
static_assert(offsetof(CFogging, heapBlock2C) == 0x2C, "CFogging::heapBlock2C");
static_assert(offsetof(CFogging, unknownFlag4C) == 0x4C, "CFogging::unknownFlag4C");
}

void CC_THISCALL S4R_CFogging_Reset(game::CFogging *self);
bool CC_THISCALL S4R_CFogging_IsCellVisible(game::CFogging *self, int x, int y);

#endif
