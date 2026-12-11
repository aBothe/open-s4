/* CWalkingShip.cpp - CWalkingShip (CWalking.hpp): 0x5253C0, its overrides 0x525400, 0x525440, 0x525470 */
#include "s4.h"
#include "game/movement/CWalkingShip.hpp"

/* the word per cell the ship reads (a pointer at 0xA094C8; its owner is not known) */
#define WALK_SHIP_CELL_WORD  (*(uint16_t **)0x00A094C8)

namespace game {
namespace movement {

/* 0x5253C0 (fastcall, no argument): the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC); kind 4, the int at +0x34 is 0x100 */
CWalking *CWalkingShip::Construct(CWalking *self)
{
    return CWalking::Init(self, (void *)0x005F94AC, 4, 0x100);
}

/* 0x525410 (thiscall, one argument): the deleting destructor of CWalkingShip (vtable 0x5F94AC): the base
   destructor (through the thunk 0x525430), then free when bit 0 of flags is set */
void *CWalkingShip::DeletingDestructor(CWalking *self, int flags)
{
    return self->DeletingDestructor(flags);
}

/* 0x525400 (thiscall, no argument; slot 15 of the vtable 0x5F94AC): the kind of the ship */
int CWalkingShip::Kind()
{
    return 4;
}

/* 0x525440 (thiscall, one argument; slot 5 of the vtable 0x5F94AC): (word & 0xC300) == 0xC000 */
int CWalkingShip::CellFlagClear(CWalking *self, int cell)
{
    (void)self;
    uint32_t word = WALK_SHIP_CELL_WORD[cell];
    return (word & 0xC300) == 0xC000 ? 1 : 0;
}

/* 0x525470 (thiscall, one argument; slot 6 of the vtable 0x5F94AC): 1 when bit 11 of the word is clear */
int CWalkingShip::CellClosed(CWalking *self, int cell)
{
    (void)self;
    uint32_t word = WALK_SHIP_CELL_WORD[cell];
    return ((word >> 11) & 1) ^ 1;
}

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingShip_Construct(game::movement::CWalking *self)
{
    return game::movement::CWalkingShip::Construct(self);
}

CC_THISCALL void *S4R_CWalkingShip_DeletingDestructor(game::movement::CWalking *self, int flags)
{
    return game::movement::CWalkingShip::DeletingDestructor(self, flags);
}

CC_THISCALL int S4R_CWalkingShip_Kind(game::movement::CWalking *self)
{
    (void)self;
    return game::movement::CWalkingShip::Kind();
}

CC_THISCALL int S4R_CWalkingShip_CellFlagClear(game::movement::CWalking *self, int cell)
{
    return game::movement::CWalkingShip::CellFlagClear(self, cell);
}

CC_THISCALL int S4R_CWalkingShip_CellClosed(game::movement::CWalking *self, int cell)
{
    return game::movement::CWalkingShip::CellClosed(self, cell);
}
