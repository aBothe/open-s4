/* game/tasks/CEntityEvent.hpp - the event that the simulation posts to an entity (RTTI CEntityEvent, vtable 0x5C2524, 0x18 bytes).
   The field names are the game's own (the trace line "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u", 0x62C6C0); the
   meaning of the data words is a guess from the uses (IFlyingEntity::UnloadPassengers, CCart::ReleaseGarrison). The entity gets
   it through its vtable slot 20 (0x50) or, from its event vector (+0x34), through slot 27 (MovingEntity::ConvertEventIntoGoal). */
#ifndef S4R_CENTITYEVENT_HPP
#define S4R_CENTITYEVENT_HPP

#include "msvc6.h"

namespace msvc6 { class OStream; class IStream; template <class T> struct Vector; template <class T> struct DequeIterator; template <class T> struct DequeRecord; }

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

    /* 0x472B10 (thiscall, one stack argument: the stream; ret 4; returns this): the load of one event. The vtable 0x5C2524 is stored
       first. The version is read; when it is not 1 an exception is thrown (0x404200 stores the vtable 0x5C1B88 in a local, then
       0x5B0280 throws it with the info 0x60C650; it does not return). Then five ints: event, type, data0, data1, data2. */
    CEntityEvent *Read(msvc6::IStream &stream);
    /* 0x471870 (thiscall, one argument: the source; ret 4; returns this): the assignment. The fields +4..+0x14 of the source are
       copied; the vtable is not written. */
    CEntityEvent *AssignFields(const CEntityEvent *src);
    /* 0x471830 (cdecl, the destination and the source; ret 0; returns the destination): the copy construction. The fields as
       AssignFields, then the vtable 0x5C2524 at +0 (the original stores another vtable first, which nothing reads). Nothing is
       done for a null destination, and null is returned. */
    static CEntityEvent *ConstructCopy(CEntityEvent *dst, const CEntityEvent *src);
    /* 0x471430 (thiscall on the VC6 vector of events, three stack arguments: the position, the count, the value; ret 0xC):
       the fill insert of VC6 for CEntityEvent. New elements are copy-constructed (0x471830: the vtable 0x5C2524 and the
       fields +4..+0x14), moved and filled elements are assigned (0x471870: the fields only). No caller reads eax. */
    static void InsertN(msvc6::Vector<CEntityEvent> &list, CEntityEvent *pos, unsigned count, const CEntityEvent *value);
    /* 0x471410 (stdcall, two stack arguments: the first element and the end, exclusive; ret 8): stores the vtable 0x5C2524 at +0 of
       each 0x18-byte element of the range and nothing else (the fill that the vector reallocation runs on new elements). */
    static void CC_STDCALL ConstructRange(CEntityEvent *first, CEntityEvent *end);
};

static_assert(sizeof(CEntityEvent) == 0x18, "CEntityEvent is 0x18 bytes");

}

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::tasks::CEntityEvent *self);
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::tasks::CEntityEvent *self, unsigned flags);
void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::tasks::CEntityEvent *self);
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_AssignFields(game::tasks::CEntityEvent *self, const game::tasks::CEntityEvent *src); /* 0x471870 (thiscall, ret 4) */
game::tasks::CEntityEvent *CC_CDECL S4R_CEntityEvent_ConstructCopy(game::tasks::CEntityEvent *dst, const game::tasks::CEntityEvent *src); /* 0x471830 (cdecl, ret 0) */
void CC_STDCALL S4R_CEntityEvent_ConstructRange(game::tasks::CEntityEvent *first, game::tasks::CEntityEvent *end); /* 0x471410 (stdcall, ret 8) */
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_Read(game::tasks::CEntityEvent *self, msvc6::IStream *stream); /* 0x472B10 (thiscall, ret 4) */
/* the DequeIterator<CEntityEvent> steps (msvc6_deque.h; 0x18-byte elements, blocks of 170) and the map allocation of a record */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Init(msvc6::DequeIterator<game::tasks::CEntityEvent> *self, game::tasks::CEntityEvent *elem, game::tasks::CEntityEvent **slot); /* 0x472300 (thiscall, ret 8; returns this) */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Increment(msvc6::DequeIterator<game::tasks::CEntityEvent> *self); /* 0x4723E0 (thiscall, ret 0; returns this) */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Decrement(msvc6::DequeIterator<game::tasks::CEntityEvent> *self); /* 0x472410 (thiscall, ret 0; returns this) */
void CC_THISCALL S4R_CEntityEventDequeIter_Add(msvc6::DequeIterator<game::tasks::CEntityEvent> *self, int n); /* 0x472330 (thiscall, ret 4) */
game::tasks::CEntityEvent **CC_THISCALL S4R_CEntityEventDequeRecord_AllocMap(msvc6::DequeRecord<game::tasks::CEntityEvent> *self); /* 0x4721D0 (thiscall, ret 0; returns the map) */
uint32_t CC_THISCALL S4R_CEntityEventDequeRecord_PushBack(msvc6::DequeRecord<game::tasks::CEntityEvent> *self, const game::tasks::CEntityEvent *value); /* 0x471CC0 (thiscall, ret 4; returns the new count) */
uint32_t CC_THISCALL S4R_CEntityEventDequeRecord_DispatchEvent(msvc6::DequeRecord<game::tasks::CEntityEvent> *self, const game::tasks::CEntityEvent *event); /* 0x471920 (thiscall, ret 4; returns the new count for event 0x10, 0 for 0x11, event - 0x11 otherwise) */

void CC_THISCALL S4R_CEntityEvent_Dump(game::tasks::CEntityEvent *self, void *stream); /* 0x472B90 (thiscall, ret 4) */

/* 0x471430 (thiscall: the vector in ecx; ret 0xC) */

#endif
