/**
 * @file CEntityEvent.cpp
 * @brief CEntityEvent (game/tasks/CEntityEvent.hpp, vtable 0x5C2524): the getter at slot 0
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "msvc6_stream.h"
#include "msvc6_vector.h"
#include "msvc6_deque.h"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "CS4InvalidMapException.hpp"

namespace game::tasks {

/* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0): the global at 0x62C724 */
int32_t CEntityEvent::ReturnGlobal62C724()
{
    return GAME_VAR(int32_t, 0x0062C724);
}

} /* namespace game::tasks */

int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::tasks::CEntityEvent *self)
{
    const int32_t result = self->ReturnGlobal62C724();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4723C0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The vtable is stored, then bit 0 of the flags
   frees the block with operator delete (0x5AFEF6, cdecl). */
game::tasks::CEntityEvent *game::tasks::CEntityEvent::DeletingDestructor(unsigned flags)
{
    vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C2524u));
    if ((flags & 1u) != 0)
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(this);
    return this;
}

game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::tasks::CEntityEvent *self, unsigned flags)
{
    game::tasks::CEntityEvent *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace game::tasks {

/* 0x41A220 (thiscall, no arguments; ret 0): the constructor body, the store of the vtable only */
void CEntityEvent::SetVtableOnly()
{
    StoreVtable<0x005C2524u>(this);
}

} /* namespace game::tasks */

void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::tasks::CEntityEvent *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x472B90 (thiscall, one argument: the stream; ret 4; virtual slot 1 of 0x5C2524): the debug dump (see CEntityEvent.hpp). */
void game::tasks::CEntityEvent::Dump(msvc6::OStream &os)
{
    S4R_ObjectBase_WriteStamp(reinterpret_cast<game::simulation::ObjectBase *>(this), &os); /* 0x408740 */
    os << ' ' << 1u << ' ' << ' ' << event << ' ' << ' ' << type << ' ' << ' ' << data0 << ' ' << ' ' << data1 << ' '
       << ' ' << data2 << ' ';
}

void CC_THISCALL S4R_CEntityEvent_Dump(game::tasks::CEntityEvent *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::tasks {

/* 0x472B10 (thiscall, one stack argument: the stream; ret 4; returns this): the load of one event (see the header) */
CEntityEvent *CEntityEvent::Read(msvc6::IStream &stream)
{
    vtbl = reinterpret_cast<void *>(0x005C2524u);
    unsigned version = 0;
    stream >> &version;
    if (version != 1u) {
        uint32_t exc = 0;
        S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(reinterpret_cast<CS4InvalidMapException *>(&exc)); /* 0x404200 */
        ((void(CC_STDCALL *)(void *, const void *))0x005B0280u)(&exc, reinterpret_cast<const void *>(0x0060C650u));
    }
    stream >> &event;
    stream >> &type;
    stream >> &data0;
    stream >> &data1;
    stream >> &data2;
    return this;
}

/* 0x471870 (thiscall, one argument: the source; ret 4; returns this): the assignment moves the fields, not the vtable */
CEntityEvent *CEntityEvent::AssignFields(const CEntityEvent *src)
{
    event = src->event;
    type = src->type;
    data0 = src->data0;
    data1 = src->data1;
    data2 = src->data2;
    return this;
}

/* 0x471830 (cdecl, the destination and the source; ret 0; returns the destination): the copy construction, nothing for a null
   destination (null is returned then). The original's intermediate vtable store (0x5C2224) is not observable and is left out. */
CEntityEvent *CEntityEvent::ConstructCopy(CEntityEvent *dst, const CEntityEvent *src)
{
    if (dst == nullptr)
        return nullptr;
    dst->AssignFields(src);
    dst->vtbl = reinterpret_cast<void *>(0x005C2524u);
    return dst;
}

void CEntityEvent::InsertN(msvc6::Vector<CEntityEvent> &list, CEntityEvent *pos, unsigned count, const CEntityEvent *value)
{
    using Fn = void(CC_THISCALL *)(void *, CEntityEvent *, unsigned, const CEntityEvent *);
    /* 0x471430 (thiscall on the vector, three stack arguments; ret 0xC). Not rebuilt: the port was not verified against the
       listing, so the original runs, called by its address. */
    reinterpret_cast<Fn>(static_cast<uintptr_t>(0x00471430u))(&list, pos, count, value);
}

} /* namespace game::tasks */

/* 0x471870 (thiscall, one argument: the source; ret 4; returns this): hook entry of AssignFields */
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_AssignFields(game::tasks::CEntityEvent *self, const game::tasks::CEntityEvent *src)
{
    game::tasks::CEntityEvent *r = self->AssignFields(src);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x471830 (cdecl, the destination and the source; ret 0): hook entry of ConstructCopy */
game::tasks::CEntityEvent *CC_CDECL S4R_CEntityEvent_ConstructCopy(game::tasks::CEntityEvent *dst, const game::tasks::CEntityEvent *src)
{
    game::tasks::CEntityEvent *r = game::tasks::CEntityEvent::ConstructCopy(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x472300 (thiscall, two stack arguments: the element, the map slot; ret 8; returns this): DequeIterator<CEntityEvent>::Init (the
   template's body, msvc6_deque.h) */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Init(msvc6::DequeIterator<game::tasks::CEntityEvent> *self,
                                                                                              game::tasks::CEntityEvent *elem, game::tasks::CEntityEvent **slot)
{
    self->Init(elem, slot);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4723E0 (thiscall, no arguments; ret 0; returns this): operator++ of the CEntityEvent deque iterator */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Increment(msvc6::DequeIterator<game::tasks::CEntityEvent> *self)
{
    self->Increment();
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x472410 (thiscall, no arguments; ret 0; returns this): operator-- of the CEntityEvent deque iterator */
msvc6::DequeIterator<game::tasks::CEntityEvent> *CC_THISCALL S4R_CEntityEventDequeIter_Decrement(msvc6::DequeIterator<game::tasks::CEntityEvent> *self)
{
    self->Decrement();
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4721D0 (thiscall, no arguments; ret 0; returns the new map): the map of block pointers of a CEntityEvent deque record is
   allocated with mapSize slots (the byte count mapSize * 4, or 0 when that is negative). The map is stored at +0x24. */
game::tasks::CEntityEvent **CC_THISCALL S4R_CEntityEventDequeRecord_AllocMap(msvc6::DequeRecord<game::tasks::CEntityEvent> *self)
{
    int32_t bytes = static_cast<int32_t>(self->mapSize << 2);
    if (bytes < 0)
        bytes = 0;
    self->map = static_cast<game::tasks::CEntityEvent **>(msvc6::DequeAlloc(static_cast<uint32_t>(bytes)));
    S4R_NO_TAIL_JUMP();
    return self->map;
}

/* 0x472B10 (thiscall, one stack argument: the stream; ret 4; returns this): hook entry of Read */
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_Read(game::tasks::CEntityEvent *self, msvc6::IStream *stream)
{
    game::tasks::CEntityEvent *r = self->Read(*stream);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x472330 (thiscall, one stack argument: n; ret 4): hook entry of DequeIterator<CEntityEvent>::Add (the template's body). The
   original leaves arithmetic residue in eax on the no-block-change path; callers are not known to read it, so this is void. */
void CC_THISCALL S4R_CEntityEventDequeIter_Add(msvc6::DequeIterator<game::tasks::CEntityEvent> *self, int n)
{
    self->Add(n);
    S4R_NO_TAIL_JUMP();
}
