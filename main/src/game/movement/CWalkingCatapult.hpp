/* game/movement/CWalkingCatapult.hpp - the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460), see CWalking.hpp */
#ifndef S4R_CWALKINGCATAPULT_HPP
#define S4R_CWALKINGCATAPULT_HPP

#include "game/map/CTilingState.hpp"
#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalkingCatapult.cpp */

namespace game {
namespace movement {

class CWalkingCatapult {
public:
    /* 0x9A4128: the table pointer of the cell map: a walker index word per cell (a word of 0x8000 or more is none) */
    static uint16_t *&CatapultIndex() { return ::game::map::CTilingState::Instance().tileIdGrids[1]; }
    /* 0x524F00 (fastcall, no argument): the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460); kind 3, the int at +0x34 is 0x200 */
    static CWalking *Construct(CWalking *self);
    /* 0x524F50 (thiscall, one argument): the deleting destructor of CWalkingCatapult (vtable 0x5F9460): the base
       destructor, then free when bit 0 of flags is set */
    static void *DeletingDestructor(CWalking *self, int flags);
    /* 0x525170 (thiscall, two arguments: pos, b; ret 8; slot 4): the catapult's neighbour scan, see CWalkingCatapult_Scan.cpp */
    static int Scan(CWalking *self, int pos, int b);
    /* 0x524F40 (thiscall, no argument; slot 15): the kind of the catapult, 3 */
    static int Kind();
    /* 0x524F80 (thiscall, one argument; slot 5): 1 when the cell's word at 0x68299C is 1 to 0xBFFF (the word minus one
       is below 0xBFFF), 0 otherwise */
    static int CellFlagClear(CWalking *self, int cell);
    /* 0x524FA0 (thiscall, one argument; slot 6): 1 when none of the seven cells around cell (the cell itself and six
       neighbours in the 64-wide grid, see the body) is open: a cell is open when its blocked bit is clear and its
       cost word is not 0. The base class's CellClosed (0x523960) is not used here. */
    static int CellClosed(CWalking *self, int cell);
    /* 0x525040 (thiscall, one argument; slot 7): the low word of the record's +4 of the walker index, where the index
       is the word at 0x9A4128 of the cell, or 0 when that word is 0x8000 or more */
    static int RecordValue(CWalking *self, int index);
    /* 0x525070 (thiscall, one argument; slot 16): the index word at 0x9A4128 of the argument, or 0 when it is 0x8000 or more */
    static int RecordIndex(CWalking *self, int index);
};

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingCatapult_Construct(game::movement::CWalking *self);
CC_THISCALL void *S4R_CWalkingCatapult_DeletingDestructor(game::movement::CWalking *self, int flags);
CC_THISCALL int S4R_CWalkingCatapult_Kind(game::movement::CWalking *self);
CC_THISCALL int S4R_CWalkingCatapult_Scan(game::movement::CWalking *self, int pos, int b);
CC_THISCALL int S4R_CWalkingCatapult_CellFlagClear(game::movement::CWalking *self, int cell);
CC_THISCALL int S4R_CWalkingCatapult_CellClosed(game::movement::CWalking *self, int cell);
CC_THISCALL int S4R_CWalkingCatapult_RecordValue(game::movement::CWalking *self, int index);
CC_THISCALL int S4R_CWalkingCatapult_RecordIndex(game::movement::CWalking *self, int index);
CC_THISCALL int S4R_CWalkingCatapult_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out);

#endif
