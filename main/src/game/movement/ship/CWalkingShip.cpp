/* CWalkingShip.cpp - CWalkingShip (CWalking.hpp): 0x5253C0, its overrides 0x525400, 0x525440, 0x525470 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/movement/ship/CWalkingShip.hpp"
#include "game/movement/WalkKinds.hpp"
#include "game/map/Landscape.hpp"

namespace game {
namespace movement {
namespace ship {

/* 0x5253C0 (fastcall, no argument): the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC); kind 4, the int at +0x34 is 0x100 */
CWalkingShip::CWalkingShip() : CWalkingBase(4, 0x100)
{
}

/* the constructor in the walker kinds table's form (the ship takes no argument) */
static CWalking *ConstructKind(CWalking *self, int arg)
{
    (void)arg;
    return new (self) CWalkingShip();
}

/* registers the ship kind (4): its constructor and its end handler (CWalkingShip_Walk.cpp); S4R_RunGame calls it at startup */
void CWalkingShip::RegisterKind()
{
    WalkKinds::Register(4, ConstructKind, &CWalkingShip::WalkEnd);
}

/* 0x525410 (thiscall, one argument): the deleting destructor of CWalkingShip (vtable 0x5F94AC): the base
   destructor (through the thunk 0x525430), then free when bit 0 of flags is set */
void *CWalkingShip::DeletingDestructor(int flags)
{
    this->CWalkingShip::~CWalkingShip();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x525400 (thiscall, no argument; slot 15 of the vtable 0x5F94AC): the kind of the ship */
int CWalkingShip::Kind()
{
    return 4;
}

/* 0x525440 (thiscall, one argument; slot 5 of the vtable 0x5F94AC): (word & 0xC300) == 0xC000 */
int CWalkingShip::CellFlagClear(int cell)
{
    uint32_t word = game::map::Landscape::Get().ShipWords()[cell];
    return (word & 0xC300) == 0xC000 ? 1 : 0;
}

/* 0x525470 (thiscall, one argument; slot 6 of the vtable 0x5F94AC): 1 when bit 11 of the word is clear */
int CWalkingShip::CellClosed(int cell)
{
    uint32_t word = game::map::Landscape::Get().ShipWords()[cell];
    return ((word >> 11) & 1) ^ 1;
}

}
}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingShip_Construct(game::movement::CWalking *self)
{
    return new (self) game::movement::ship::CWalkingShip();
}

CC_THISCALL void *S4R_CWalkingShip_DeletingDestructor(game::movement::CWalking *self, int flags)
{
    return static_cast<game::movement::ship::CWalkingShip *>(self)->CWalkingShip::DeletingDestructor(flags);
}

CC_THISCALL int S4R_CWalkingShip_Kind(game::movement::CWalking *self)
{
    return static_cast<game::movement::ship::CWalkingShip *>(self)->CWalkingShip::Kind();
}

CC_THISCALL int S4R_CWalkingShip_CellFlagClear(game::movement::CWalking *self, int cell)
{
    return static_cast<game::movement::ship::CWalkingShip *>(self)->CWalkingShip::CellFlagClear(cell);
}

CC_THISCALL int S4R_CWalkingShip_CellClosed(game::movement::CWalking *self, int cell)
{
    return static_cast<game::movement::ship::CWalkingShip *>(self)->CWalkingShip::CellClosed(cell);
}
