/**
 * @file CEntityEvent.cpp
 * @brief CEntityEvent (game/tasks/CEntityEvent.hpp, vtable 0x5C2524): the getter at slot 0
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "msvc6_stream.h"
#include "engine/bbsupport/CBBException.hpp"
#include "msvc6_vector.h"
#include "msvc6_deque.h"
#include "game/tasks/CEntityEvent.hpp"
#include "game/EntityConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "CS4InvalidMapException.hpp"

namespace game::tasks {

/* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0): the global at 0x62C724 */
int32_t CEntityEvent::ReturnGlobal62C724()
{
    return GAME_VAR(int32_t, EXE_ADDRESS(0x0062C724));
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
    vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524u)));
    if ((flags & 1u) != 0)
        msvc6::OperatorDelete(this);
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
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005C2524u)));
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
    vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    unsigned version = 0;
    stream >> &version;
    if (version != 1u) {
        uint32_t exc = 0;
        S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(reinterpret_cast<CS4InvalidMapException *>(&exc)); /* 0x404200 */
        msvc6::CxxThrowException(&exc, engine::bbsupport::CBBException::ThrowInfo());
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
    dst->vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    return dst;
}

void CEntityEvent::InsertN(msvc6::Vector<CEntityEvent> &list, CEntityEvent *pos, unsigned count, const CEntityEvent *value)
{
    using Fn = void(CC_THISCALL *)(void *, CEntityEvent *, unsigned, const CEntityEvent *);
    /* 0x471430 (thiscall on the vector, three stack arguments; ret 0xC). Not rebuilt: the port was not verified against the
       listing, so the original runs, called by its address. */
    reinterpret_cast<Fn>(static_cast<uintptr_t>(EXE_ADDRESS(0x00471430u)))(&list, pos, count, value);
}

void CEntityEvent::ConstructRange(CEntityEvent *first, CEntityEvent *end)
{
    for (CEntityEvent *element = first; element != end; ++element)
        element->vtbl = ENTITY_EVENT_VTBL;
}

} /* namespace game::tasks */

/* 0x471870 (thiscall, one argument: the source; ret 4; returns this): hook entry of AssignFields */
game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_AssignFields(game::tasks::CEntityEvent *self, const game::tasks::CEntityEvent *src)
{
    game::tasks::CEntityEvent *r = self->AssignFields(src);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x471410 (stdcall, two stack arguments: the first element and the end; ret 8): hook entry of ConstructRange */
void CC_STDCALL S4R_CEntityEvent_ConstructRange(game::tasks::CEntityEvent *first, game::tasks::CEntityEvent *end)
{
    game::tasks::CEntityEvent::ConstructRange(first, end);
    S4R_NO_TAIL_JUMP();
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

namespace {

using EntityEventDeque = msvc6::DequeRecord<game::tasks::CEntityEvent>;
using EntityEventDequeIter = msvc6::DequeIterator<game::tasks::CEntityEvent>;

/* the game's cap of the event record: a push at 16 events is refused and the count is returned (the reason of the cap is not known) */
constexpr uint32_t kEntityEventRecordCapacity = 16;

/* the block of the record is 0xFF0 bytes: 170 events of 0x18 bytes (the DequeIterator block of 0x1000 bytes does not match) */
constexpr uint32_t kEntityEventBlockBytes = 0xFF0;

/* the back of the record gets block: the map grows when the end's slot is the last one (0x4721F0 copies the used slots to the
   middle of a map of twice the size and frees the old map); the begin keeps its cursor, the end is the block's start. The count
   does not change. */
void LinkBlockAtBack(EntityEventDeque *record, game::tasks::CEntityEvent *block)
{
    if (record->end.node < record->map + record->mapSize - 1) {
        record->end.node += 1;
        *record->end.node = block;
        record->end.Init(block, record->end.node);
        return;
    }
    const int32_t usedSlots = static_cast<int32_t>(record->end.node - record->begin.node) + 1;
    int32_t bytes = static_cast<int32_t>(2 * usedSlots) * 4;
    if (bytes < 0)
        bytes = 0;
    game::tasks::CEntityEvent **grown = static_cast<game::tasks::CEntityEvent **>(msvc6::DequeAlloc(static_cast<uint32_t>(bytes)));
    game::tasks::CEntityEvent **copied = grown + usedSlots / 2;
    game::tasks::CEntityEvent **dst = copied;
    for (game::tasks::CEntityEvent **src = record->begin.node; src != record->end.node + 1; ++src, ++dst)
        *dst = *src;
    msvc6::DequeFree(record->map);
    record->map = grown;
    record->mapSize = static_cast<uint32_t>(2 * usedSlots);
    copied[usedSlots] = block;
    record->begin.Init(record->begin.cur, copied);
    record->end.Init(block, copied + usedSlots);
}

} /* namespace */

/* 0x471CC0 (thiscall, one stack argument: the event to copy in; ret 4; returns the new element count in eax): push_back of the
   CEntityEvent record (msvc6::DequeRecord). A record of 16 events takes no more and returns its count. The event is copied into
   the end's place (0x471830); a block that the place fills is followed by a new block at the back, allocated after the copy. An
   empty record gets a map of two slots and its first element in the middle of the block. */
uint32_t CC_THISCALL S4R_CEntityEventDequeRecord_PushBack(EntityEventDeque *self, const game::tasks::CEntityEvent *value)
{
    if (self->count >= kEntityEventRecordCapacity) {
        S4R_NO_TAIL_JUMP();
        return self->count;
    }
    if (self->count != 0 && self->end.cur != self->end.blockEnd) {
        game::tasks::CEntityEvent *place = self->end.cur;
        self->end.cur = place + 1;
        game::tasks::CEntityEvent::ConstructCopy(place, value);
        if (self->end.cur == self->end.blockEnd) {
            game::tasks::CEntityEvent *block = static_cast<game::tasks::CEntityEvent *>(msvc6::DequeAlloc(kEntityEventBlockBytes));
            LinkBlockAtBack(self, block);
        }
        self->count += 1;
        S4R_NO_TAIL_JUMP();
        return self->count;
    }
    game::tasks::CEntityEvent *block = static_cast<game::tasks::CEntityEvent *>(msvc6::DequeAlloc(kEntityEventBlockBytes));
    if (self->count == 0) {
        self->mapSize = 2;
        self->map = static_cast<game::tasks::CEntityEvent **>(msvc6::DequeAlloc(2 * sizeof(game::tasks::CEntityEvent *)));
        self->map[1] = block;
        self->begin.Init(block + EntityEventDequeIter::BlockElems / 2, &self->map[1]);
        self->end = self->begin;
    } else {
        LinkBlockAtBack(self, block);
    }
    game::tasks::CEntityEvent *place = self->end.cur;
    self->end.cur = place + 1;
    game::tasks::CEntityEvent::ConstructCopy(place, value);
    self->count += 1;
    S4R_NO_TAIL_JUMP();
    return self->count;
}
