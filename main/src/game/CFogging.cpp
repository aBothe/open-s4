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

#define MAP_WIDTH GAME_VAR(int, 0x006829A8) /* the map width in cells (the map is square) */

/* the game's free (cdecl, one argument), see CAIAgent.cpp */
static void GameFree(void *p)
{
    ((void(CC_CDECL *)(void *))0x005AFEF6)(p);
}

/* 0x51ad90 (ret 0): clears the state; the cell grid and the mode go to zero, the two heap blocks are freed */
void CFogging::Reset()
{
    flag4    = 0;
    cells    = NULL;
    reserved0C = 0;
    mode     = 0;
    reserved14 = 0;
    if (first28 != NULL) {
        GameFree(first28);
        first28 = NULL;
    }
    if (second2C != NULL) {
        GameFree(second2C);
        second2C = NULL;
    }
    flag4C = 0;
    flag4D = 0;
    flag4E = 0;
}

/* 0x51b630 (ret 8): the cell (x, y) is visible when the fog state of the cell is below 3. The state is the byte +3 of
   the cell (W cells in a row, four bytes a cell); its low three bits are the first field, the next three the second.
   The mode picks the field: 1 switches to the second at fadeCounter >= 15, 2 at rows below rowLimit. Modes 0 and 3+
   have no rule: every cell with a grid is visible. No grid: nothing is visible. */
bool CFogging::IsCellVisible(int x, int y)
{
    const int W = MAP_WIDTH;
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)W)
        return false;
    if (cells == NULL)
        return false;

    const uint8_t *grid = (const uint8_t *)cells;
    const uint8_t state = grid[(W * y + x) * 4 + 3];
    const unsigned first  = state & 7u;
    const unsigned second = (state >> 3) & 7u;

    unsigned value;
    switch (mode) {
    case 1:
        value = ((unsigned)fadeCounter >= 15u) ? second : first;
        break;
    case 2:
        value = (y > rowLimit) ? second : first;
        break;
    default:
        return true;
    }
    return value < 3u;
}

void CC_THISCALL S4R_CFogging_Reset(CFogging *self) { self->Reset(); }
bool CC_THISCALL S4R_CFogging_IsCellVisible(CFogging *self, int x, int y) { return self->IsCellVisible(x, y); }
