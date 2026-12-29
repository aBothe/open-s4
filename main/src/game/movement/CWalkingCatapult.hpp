/* game/movement/CWalkingCatapult.hpp - the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460), see CWalking.hpp */
#ifndef S4R_CWALKINGCATAPULT_HPP
#define S4R_CWALKINGCATAPULT_HPP

#include "game/map/CTilingState.hpp"
#include "msvc6.h"
#include "game/movement/CWalkingBase.hpp"

/* CWalkingCatapult.cpp */

namespace game {
namespace movement {

class CWalkingCatapult final : public CWalkingBase {
public:
    /* 0x9A4128: the table pointer of the cell map: a walker index word per cell (a word of 0x8000 or more is none) */
    static uint16_t *&CatapultIndex() { return ::game::map::CTilingState::Instance().tileIdGrids[1]; }
    /* 0x524F00 (fastcall, no argument): the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460); kind 3, the int at +0x34 is 0x200 */
    CWalkingCatapult();
    /* 0x524F40 (thiscall, no argument; slot 15): the kind of the catapult, 3 */
    int Kind() override;
    /* 0x525170 (thiscall, two arguments: pos, b; ret 8; slot 4): the catapult's neighbour scan, see CWalkingCatapult_Scan.cpp */
    int Scan(game::map::MapPosition pos, int b) override;
    /* 0x524F80 (thiscall, one argument; slot 5): 1 when the cell's word at 0x68299C is 1 to 0xBFFF (the word minus one
       is below 0xBFFF), 0 otherwise */
    int CellFlagClear(int cell) override;
    /* 0x524FA0 (thiscall, one argument; slot 6): 1 when none of the seven cells around cell (the cell itself and six
       neighbours in the 64-wide grid, see the body) is open: a cell is open when its blocked bit is clear and its
       cost word is not 0. The base class's CellClosed (0x523960) is not used here */
    int CellClosed(int cell) override;
    /* 0x525040 (thiscall, one argument; slot 7): the record's sector of the walker index (RecordIndex), see the body */
    int RecordValue(int index) override;
    /* 0x525070 (thiscall, one argument; slot 16): the index word at 0x9A4128 of the argument, or 0 when it is 0x8000 or more */
    int RecordIndex(int index) override;
    /* 0x525090 (thiscall, three arguments; ret 0xC; slot 17): the catapult's search, see CWalkingCatapult_Search.cpp */
    int Search(int start, int goal, uint8_t *out) override;
    /* 0x524F50 (thiscall, one argument): the deleting destructor of CWalkingCatapult (vtable 0x5F9460): the destructor, then
       free when bit 0 of flags is set. Returns this */
    void *DeletingDestructor(int flags);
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
