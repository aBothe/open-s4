/* game/CFogging.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CFogging: the fog of war of the local player (the object at 0x66063C, vtable 0x5F7DEC). The savegame writes it
 * as "FOG". Only the fields and methods that are rebuilt are named here. */
#ifndef S4R_CFOGGING_HPP
#define S4R_CFOGGING_HPP

#include "msvc6.h"

/* CFogging.cpp */

namespace game {
struct CFogging {
    static CFogging *&Current() { return GAME_VAR(CFogging *, 0x0066063C); } /* the pointer at 0x66063C */

    void    *vtable;         /* +0x00 */
    uint8_t  flag4;          /* +0x04: cleared by Reset */
    uint8_t  pad5[3];
    void    *cells;          /* +0x08: the cell grid (four bytes a cell). Reset clears it, and with no grid no cell is
                                visible (IsCellVisible returns false) */
    uint32_t reserved0C;     /* +0x0C: cleared by Reset */
    int      mode;           /* +0x10: the fog rule of the cell test: 0 and 3+ = every cell visible, 1 = counter rule,
                                2 = row rule (see IsCellVisible) */
    int      reserved14;     /* +0x14: cleared by Reset */
    char     pad18[0x1C - 0x18];
    int      fadeCounter;    /* +0x1C: mode 1 switches to the second field when it reaches 15 */
    char     pad20[0x24 - 0x20];
    int      rowLimit;       /* +0x24: mode 2 uses the second field for rows past this one */
    void    *first28;        /* +0x28: heap block, freed by Reset */
    void    *second2C;       /* +0x2C: heap block, freed by Reset */
    char     pad30[0x4C - 0x30];
    uint8_t  flag4C;         /* +0x4C: cleared by Reset */
    uint8_t  flag4D;         /* +0x4D: cleared by Reset */
    uint8_t  flag4E;         /* +0x4E: cleared by Reset */

    /* 0x51ad90 (ret 0): clears the state, frees the two heap blocks (the game's free, 0x5AFEF6) and the flags */
    void Reset();
    /* 0x51b630 (ret 8): whether the cell (x, y) is visible for the local player. The cell grid (W cells wide, the
       width at 0x6829A8, four bytes a cell) is at +0x08; the byte +3 of a cell is the fog state. */
    bool IsCellVisible(int x, int y);
};
static_assert(offsetof(CFogging, cells) == 0x08, "CFogging::cells");
static_assert(offsetof(CFogging, mode) == 0x10, "CFogging::mode");
static_assert(offsetof(CFogging, reserved14) == 0x14, "CFogging::reserved14");
static_assert(offsetof(CFogging, fadeCounter) == 0x1C, "CFogging::fadeCounter");
static_assert(offsetof(CFogging, rowLimit) == 0x24, "CFogging::rowLimit");
static_assert(offsetof(CFogging, first28) == 0x28, "CFogging::first28");
static_assert(offsetof(CFogging, second2C) == 0x2C, "CFogging::second2C");
static_assert(offsetof(CFogging, flag4C) == 0x4C, "CFogging::flag4C");
}

void CC_THISCALL S4R_CFogging_Reset(game::CFogging *self);
bool CC_THISCALL S4R_CFogging_IsCellVisible(game::CFogging *self, int x, int y);

#endif
