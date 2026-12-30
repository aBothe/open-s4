/* game/movement/ship/CWalkingShip.hpp - the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC), see CWalking.hpp */
#ifndef S4R_CWALKINGSHIP_HPP
#define S4R_CWALKINGSHIP_HPP

#include "msvc6.h"
#include "game/movement/CWalkingBase.hpp"
#include "game/movement/WalkFrame.hpp"

/* CWalkingShip.cpp */

namespace game {
namespace movement {
namespace ship {

class CWalkingShip final : public CWalkingBase {
public:
    /* 0x5253C0 (fastcall, no argument): the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC); kind 4, the int at +0x34 is 0x100 */
    CWalkingShip();
    /* 0x525400 (thiscall, no argument; slot 15): the kind of the ship, 4 */
    int Kind() override;
    /* 0x5254D0 (thiscall, two arguments: pos, b; ret 8; slot 4): the ship's neighbour scan, see CWalkingShip_Scan.cpp */
    int Scan(game::map::MapPosition pos, int b) override;
    /* 0x525440 (thiscall, one argument; slot 5): 1 when (the cell's word at 0xA094C8 & 0xC300) is 0xC000, i.e. bits 14
       and 15 are set and bits 8 and 9 are clear */
    int CellFlagClear(int cell) override;
    /* 0x525470 (thiscall, one argument; slot 6): 1 when bit 11 of the cell's word at 0xA094C8 is clear */
    int CellClosed(int cell) override;
    /* 0x525490 (thiscall, three arguments; ret 0xC; slot 17): the ship's search, see CShipSearch.cpp */
    int Search(int start, int goal, uint8_t *out) override;
    /* 0x525410 (thiscall, one argument): the deleting destructor of CWalkingShip (vtable 0x5F94AC): the destructor, then
       free when bit 0 of flags is set. Returns this */
    void *DeletingDestructor(int flags);
    /* the ship's end of state 6 (0x5245A7, CWalkingShip_Walk.cpp): the end handler of kind 4 in the walker kinds table */
    static bool WalkEnd(CWalking *w, WalkFrame &f, int &ret, int dir);
    /* registers the ship kind (4) in the walker kinds table (WalkKinds.hpp): its constructor and its end handler; S4R_RunGame calls it at startup */
    static void RegisterKind();
};

}
}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingShip_Construct(game::movement::CWalking *self);
CC_THISCALL void *S4R_CWalkingShip_DeletingDestructor(game::movement::CWalking *self, int flags);
CC_THISCALL int S4R_CWalkingShip_Kind(game::movement::CWalking *self);
CC_THISCALL int S4R_CWalkingShip_Scan(game::movement::CWalking *self, int pos, int b);
CC_THISCALL int S4R_CWalkingShip_CellFlagClear(game::movement::CWalking *self, int cell);
CC_THISCALL int S4R_CWalkingShip_CellClosed(game::movement::CWalking *self, int cell);

#endif
