/* game/tasks/CEntityEvent.hpp - the event that the simulation posts to an entity (RTTI CEntityEvent, vtable 0x5C2524, 0x18 bytes).
   The field names are the game's own (the trace line "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u", 0x62C6C0); the
   meaning of the data words is a guess from the uses (IFlyingEntity::UnloadPassengers, CCart::ReleaseGarrison). The entity gets
   it through its vtable slot 20 (0x50) or, from its event vector (+0x34), through slot 27 (MovingEntity::ConvertEventIntoGoal). */
#ifndef S4R_CENTITYEVENT_HPP
#define S4R_CENTITYEVENT_HPP

#include "msvc6.h"

namespace msvc6 { class OStream; template <class T> struct Vector; }

namespace game::tasks {

struct CEntityEvent {
    void *vtbl;   /* +0x00: the vtable 0x5C2524 (ENTITY_EVENT_VTBL) */
    int event;    /* +0x04: the event number (0x19, 0x11, 9 ...; "event" in the game's trace line of ConvertEventIntoGoal) */
    int type;     /* +0x08: its type (0xD with 0x11; "type" in the trace line) */
    int data0;    /* +0x0C: the data words of the trace line; the arm and release events put a value here ... */
    int data1;    /* +0x10: ... and a position word here (x in the low word, y in the high word) */
    int data2;    /* +0x14 */

    /* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0 of 0x5C2524): returns the global at 0x62C724 (not named yet) */
    int32_t ReturnGlobal62C724();

    /* 0x4723C0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor (vtable slot 2 of 0x5C2524). It stores the
       vtable at +0x00; with bit 0 of the flags the block is freed (0x5AFEF6, cdecl). It returns this. */
    CEntityEvent *DeletingDestructor(unsigned flags);

    /* 0x41A220 (thiscall, no arguments; ret 0): the constructor body, which stores the vtable 0x5C2524 at +0x00 only */
    void SetVtableOnly();
    /* 0x472B90 (thiscall, one argument: the stream; ret 4; virtual slot 1 of 0x5C2524): the debug dump. The stamp of the base
       record (0x408740, called by address), then ' ' 1 ' ', then the ints event, type, data0, data1 and data2, each as ' ' value ' '. */
    void Dump(msvc6::OStream &os);

    /* 0x471430 (thiscall on the VC6 vector of events, three stack arguments: the position, the count, the value; ret 0xC):
       the fill insert of VC6 for CEntityEvent. New elements are copy-constructed (0x471830: the vtable 0x5C2524 and the
       fields +4..+0x14), moved and filled elements are assigned (0x471870: the fields only). No caller reads eax. */
    static void InsertN(msvc6::Vector<CEntityEvent> &list, CEntityEvent *pos, unsigned count, const CEntityEvent *value);
};

static_assert(sizeof(CEntityEvent) == 0x18, "CEntityEvent is 0x18 bytes");

}

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::tasks::CEntityEvent *self);
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::tasks::CEntityEvent *self, unsigned flags);
void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::tasks::CEntityEvent *self);

void CC_THISCALL S4R_CEntityEvent_Dump(game::tasks::CEntityEvent *self, void *stream); /* 0x472B90 (thiscall, ret 4) */

/* 0x471430 (thiscall: the vector in ecx; ret 0xC) */

#endif
