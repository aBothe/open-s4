/* game/tasks/CEntityEvent.hpp - the event that the simulation posts to an entity (RTTI CEntityEvent, 0x18 bytes).
   The field names are the game's own (the trace line "ConvertEventIntoGoal(): event %u, type %u, data %u, %u, %u", 0x62C6C0); the
   meaning of the data words is a guess from the uses (IFlyingEntity::UnloadPassengers, CCart::ReleaseGarrison). The entity gets
   it through its vtable slot 20 (0x50) or, from its event vector (+0x34), through slot 27 (MovingEntity::ConvertEventIntoGoal).
   The original vtable 0x5C2524 had two slots (0x40D8A0 and 0x472B90); the rebuilt class keeps them as virtuals 0 and 1. */
#ifndef S4R_CENTITYEVENT_HPP
#define S4R_CENTITYEVENT_HPP

#include "msvc6.h"

namespace msvc6 { template <class T> struct Vector; template <class T> struct DequeIterator; template <class T> struct DequeRecord; }
namespace io::stream { class TextReader; class TextWriter; }

namespace game::tasks {

class CEntityEvent {
public:
    /* Constructs the vptr only: the fields are left as they are (placement new over a record that already holds them). */
    CEntityEvent() {}
    CEntityEvent(int newEvent, int newType, int newData0, int newData1, int newData2)
        : event(newEvent), type(newType), data0(newData0), data1(newData1), data2(newData2) {}

    /* 0x40D8A0 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x62C724 (not named yet) */
    virtual int32_t ReturnGlobal62C724();
    /* 0x472B90 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The stamp of the base
       record (0x408740, called by address), then ' ' 1 ' ', then the ints event, type, data0, data1 and data2, each as ' ' value ' '. */
    virtual void Dump(io::stream::TextWriter &os);

    int event;    /* +0x04: the event number (0x19, 0x11, 9 ...; "event" in the game's trace line of ConvertEventIntoGoal) */
    int type;     /* +0x08: its type (0xD with 0x11; "type" in the trace line) */
    int data0;    /* +0x0C: the data words of the trace line; the arm and release events put a value here ... */
    int data1;    /* +0x10: ... and a position word here (x in the low word, y in the high word) */
    int data2;    /* +0x14 */

    /* 0x4723C0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor of the element (not a vtable
       slot). Called directly by the deque code of the exe with flags 0 (0x471B80, 0x471C53): then nothing is done. With bit 0 of the
       flags the block is freed (0x5AFEF6, cdecl). */
    CEntityEvent *DeletingDestructor(unsigned flags);

    /* 0x472B10 (thiscall, one stack argument: the stream; ret 4; returns this): the load of one event. The vptr is set first. The version
       is read; when it is not 1 an exception is thrown (0x404200 stores the vtable 0x5C1B88 in a local, then 0x5B0280 throws it with the
       info 0x60C650; it does not return). Then five ints: event, type, data0, data1, data2. */
    CEntityEvent *Read(io::stream::TextReader &stream);
    /* 0x471870 (thiscall, one argument: the source; ret 4; returns this): the assignment. The fields +4..+0x14 of the source are
       copied; the vptr is not written. */
    CEntityEvent *AssignFields(const CEntityEvent *src);
    /* 0x471830 (cdecl, the destination and the source; ret 0; returns the destination): the copy construction. The fields as
       AssignFields, then the vptr. Nothing is done for a null destination, and null is returned. */
    static CEntityEvent *ConstructCopy(CEntityEvent *dst, const CEntityEvent *src);
    /* 0x471430 (thiscall on the VC6 vector of events, three stack arguments: the position, the count, the value; ret 0xC):
       the fill insert of VC6 for CEntityEvent. New elements are copy-constructed (0x471830: the vptr and the fields +4..+0x14),
       moved and filled elements are assigned (0x471870: the fields only). No caller reads eax. */
    static void InsertN(msvc6::Vector<CEntityEvent> &list, CEntityEvent *pos, unsigned count, const CEntityEvent *value);
    /* 0x471410 (stdcall, two stack arguments: the first element and the end, exclusive; ret 8): stores the vptr at +0 of
       each 0x18-byte element of the range and nothing else (the fill that the vector reallocation runs on new elements). */
    static void CC_STDCALL ConstructRange(CEntityEvent *first, CEntityEvent *end);
};

static_assert(sizeof(CEntityEvent) == 0x18, "CEntityEvent is 0x18 bytes");

}

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::tasks::CEntityEvent *self);
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::tasks::CEntityEvent *self, unsigned flags);
/* 0x41A220 (thiscall, no arguments; ret 0): the constructor body, which stores the vptr only (placement new) */
void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::tasks::CEntityEvent *self);
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_AssignFields(game::tasks::CEntityEvent *self, const game::tasks::CEntityEvent *src); /* 0x471870 (thiscall, ret 4) */
game::tasks::CEntityEvent *CC_CDECL S4R_CEntityEvent_ConstructCopy(game::tasks::CEntityEvent *dst, const game::tasks::CEntityEvent *src); /* 0x471830 (cdecl, ret 0) */
void CC_STDCALL S4R_CEntityEvent_ConstructRange(game::tasks::CEntityEvent *first, game::tasks::CEntityEvent *end); /* 0x471410 (stdcall, ret 8) */
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_Read(game::tasks::CEntityEvent *self, io::stream::TextReader *stream); /* 0x472B10 (thiscall, ret 4) */
/* the DequeIterator<CEntityEvent> steps (msvc6_deque.h; 0x18-byte elements, blocks of 170) and the map allocation of a record */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Init(msvc6::DequeIterator<game::tasks::CEntityEvent> *self, game::tasks::CEntityEvent *elem, game::tasks::CEntityEvent **slot); /* 0x472300 (thiscall, ret 8; returns this) */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Increment(msvc6::DequeIterator<game::tasks::CEntityEvent> *self); /* 0x4723E0 (thiscall, ret 0; returns this) */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Decrement(msvc6::DequeIterator<game::tasks::CEntityEvent> *self); /* 0x472410 (thiscall, ret 0; returns this) */
void CC_THISCALL S4R_CEntityEventDequeIter_Add(msvc6::DequeIterator<game::tasks::CEntityEvent> *self, int n); /* 0x472330 (thiscall, ret 4) */
game::tasks::CEntityEvent **CC_THISCALL S4R_CEntityEventDequeRecord_AllocMap(msvc6::DequeRecord<game::tasks::CEntityEvent> *self); /* 0x4721D0 (thiscall, ret 0; returns the map) */
uint32_t CC_THISCALL S4R_CEntityEventDequeRecord_PushBack(msvc6::DequeRecord<game::tasks::CEntityEvent> *self, const game::tasks::CEntityEvent *value); /* 0x471CC0 (thiscall, ret 4; returns the new count) */
uint32_t CC_THISCALL S4R_CEntityEventDequeRecord_DispatchEvent(msvc6::DequeRecord<game::tasks::CEntityEvent> *self, const game::tasks::CEntityEvent *event); /* 0x471920 (thiscall, ret 4; returns the new count for event 0x10, 0 for 0x11, event - 0x11 otherwise) */

void CC_THISCALL S4R_CEntityEvent_Dump(game::tasks::CEntityEvent *self, void *stream); /* 0x472B90 (thiscall, ret 4) */

#endif
