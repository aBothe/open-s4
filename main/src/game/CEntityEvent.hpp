/* game/CEntityEvent.hpp - the event that the simulation posts to an entity (RTTI CEntityEvent, vtable 0x5C2524, 0x18 bytes).
   The field names are the game's own (the trace line "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u", 0x62C6C0); the
   meaning of the data words is a guess from the uses (IFlyingEntity::UnloadPassengers, CCart::ReleaseGarrison). The entity gets
   it through its vtable slot 20 (0x50) or, from its event vector (+0x34), through slot 27 (MovingEntity::ConvertEventIntoGoal). */
#ifndef S4R_CENTITYEVENT_HPP
#define S4R_CENTITYEVENT_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game::simulation {

struct CEntityEvent {
    void *vtbl;   /* +0x00: the vtable 0x5C2524 (ENTITY_EVENT_VTBL) */
    int event;    /* +0x04: the event number (0x19, 0x11, 9 ...; "event" in the game's trace line of ConvertEventIntoGoal) */
    int type;     /* +0x08: its type (0xD with 0x11; "type" in the trace line) */
    int data0;    /* +0x0C: the data words of the trace line; the arm and release events put a value here ... */
    int data1;    /* +0x10: ... and a position word here (x in the low word, y in the high word) */
    int data2;    /* +0x14 */

    /* data1 as a position, for the event kinds that carry one (x in the low word, y in the high word). The other kinds
       use data1 as a plain word, so the field stays an int. */
    game::map::MapPosition Position() const { return game::map::MapPosition(data1); }
    void SetPosition(game::map::MapPosition p) { data1 = static_cast<int>(p); }

    /* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0 of 0x5C2524): returns the global at 0x62C724 (not named yet) */
    int32_t ReturnGlobal62C724();

    /* 0x4723C0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor (vtable slot 2 of 0x5C2524). It stores the
       vtable at +0x00; with bit 0 of the flags the block is freed (0x5AFEF6, cdecl). It returns this. */
    CEntityEvent *DeletingDestructor(unsigned flags);

    /* 0x41A220 (thiscall, no arguments; ret 0): the constructor body, which stores the vtable 0x5C2524 at +0x00 only */
    void SetVtableOnly();
};

static_assert(sizeof(CEntityEvent) == 0x18, "CEntityEvent is 0x18 bytes");

}

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::simulation::CEntityEvent *self);
game::simulation::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::simulation::CEntityEvent *self, unsigned flags);
void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::simulation::CEntityEvent *self);

#endif
