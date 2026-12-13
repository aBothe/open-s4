/**
 * @file CFogging.cpp
 * @brief -
 * @details
 *   the rebuilt methods of CFogging (CFogging.hpp): the reset, and the cell visibility test that the view and the
 *   sound manager call through the vtable (VFUNC index 8 = byte offset 0x20).
 */

/* CFogging.cpp - the rebuilt methods of CFogging (CFogging.hpp) */
#include "s4.h"
#include "game/CFogging.hpp"
using game::CFogging;
using game::FogCell;
using game::FogRule;

#define MAP_WIDTH GAME_VAR(int, 0x006829A8) /* the map width in cells (the map is square) */

/* the game's free (cdecl, one argument), see CAIAgent.cpp */
static void GameFree(void *p)
{
    ((void(CC_CDECL *)(void *))0x005AFEF6)(p);
}

/* 0x51ad90 (ret 0): clears the state; the grid and the rule go to zero, the two heap blocks are freed */
void CFogging::Reset()
{
    unknownFlag04 = 0;
    cells         = NULL;
    cellLevels    = NULL;
    ruleMode      = FogRuleNone;
    unknown14     = 0;
    if (heapBlock28 != NULL) {
        GameFree(heapBlock28);
        heapBlock28 = NULL;
    }
    if (heapBlock2C != NULL) {
        GameFree(heapBlock2C);
        heapBlock2C = NULL;
    }
    unknownFlag4C = 0;
    unknownFlag4D = 0;
    unknownFlag4E = 0;
}

/* 0x51b630 (ret 8): the cell (x, y) is visible when the level picked by the rule is below 3. The state byte of the
   cell has two 3-bit levels: primaryLevel (bits 0-2) and secondaryLevel (bits 3-5). The rule picks the secondary one
   with FogRuleSwitchOnCounter (switchCounter >= 15) or FogRuleSwitchOnRow (y > switchRow). The other rules, and
   FogRuleNone with a grid, see every cell. No grid: nothing is visible. */
bool CFogging::IsCellVisible(int x, int y)
{
    const int W = MAP_WIDTH;
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)W)
        return false;
    if (cells == NULL)
        return false;

    const FogCell &cell = cells[W * y + x];
    const unsigned primaryLevel   = cell.state & 7u;
    const unsigned secondaryLevel = (cell.state >> 3) & 7u;

    unsigned level;
    switch (ruleMode) {
    case FogRuleSwitchOnCounter:
        level = ((unsigned)switchCounter >= 15u) ? secondaryLevel : primaryLevel;
        break;
    case FogRuleSwitchOnRow:
        level = (y > switchRow) ? secondaryLevel : primaryLevel;
        break;
    default:
        return true;
    }
    return level < 3u;
}

void CC_THISCALL S4R_CFogging_Reset(CFogging *self) { self->Reset(); }
bool CC_THISCALL S4R_CFogging_IsCellVisible(CFogging *self, int x, int y) { return self->IsCellVisible(x, y); }
