/*
 * game/movement/ship/CWalkingShip_Walk.cpp - the ship's end of state 6 (0x5245A7) of CWalkingBase::Walk (CWalking_Walk.cpp):
 * the kind 4 walker has its own checks of the cell's nibble. Registered as the end handler of kind 4 by
 * CWalkingShip::RegisterKind (WalkKinds.hpp); the parent no longer names the kind.
 */
#include "s4.h"
#include "game/map/HexDistance.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/WalkFrame.hpp"
#include "game/movement/ship/CWalkingShip.hpp"
#include "game/map/CellIndex.hpp"

/* the word per cell the ship reads (a pointer at 0xA094C8; its owner is not known) */
#define WALK_SHIP_CELL_WORD  (*(uint16_t **)0x00A094C8)

namespace game {
namespace movement {
namespace ship {
/* the ship's end of state 6 (0x5245A7): the kind 4 walker has its own checks of the cell's nibble */
bool CWalkingShip::WalkEnd(CWalking *w, WalkFrame &f, int &ret, int dir)
{
    const game::map::CellIndex cell = CWalking::CellOf(w->waypoint);
    if (w->CallCellFlagClear(cell) == 0) {
        w->SetState(1);                  /* 0x5246A0 */
        ret = 0x48;
        return true;
    }
    const int word = WALK_SHIP_CELL_WORD[CWalking::CellOf(w->waypoint)];
    int nibble = (word >> 4) & 0xF;
    if (nibble != 0)
        w->SetState(9);                  /* 0x5245F2 */
    if (nibble <= 2) {                   /* 0x5245FE */
        w->shipCounter = 0;
        ret = dir;
        return true;
    }
    /* 0x52462B: the goal's distance (the original's "lea edx,[ebp+2]; cmp; jl" is always taken here) */
    int d = game::map::HexDistance((w->goal & 0xFFFF) - (f.arg & 0xFFFF), (w->goal >> 16) - (f.arg >> 16));
    if (d <= 3) {
        w->SetState(3);                  /* 0x524652 */
        ret = 0x28;
        return true;
    }
    /* 0x524668 */
    int counter = w->shipCounter + 1;
    w->shipCounter = counter;
    if (counter >= 2 && nibble <= 7) {   /* 0x524685: return dir */
        ret = dir;
        return true;
    }
    ret = 0x88;                          /* 0x524691 */
    return true;
}

}
}
}
