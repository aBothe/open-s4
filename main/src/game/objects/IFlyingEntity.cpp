/**
 * @file IFlyingEntity.cpp
 * @brief IFlyingEntity (RTTI interface, vtable 0x5CB9BC; the flying entity's own part of its object: a guess for the layout, the passenger list at +0x60, the flags word at +0x50), not a class of the original's own code
 * @details
 *   `src/game/objects/IFlyingEntity.cpp` (with `IFlyingEntity.hpp`)
 *   AddPassenger (0x470230, thiscall, ret 4, bool; takes a settler on board: the list insert 0x4705E0 is `FlyingPassengerList::InsertN` (see FlyingPassengerList.hpp), the walk is released 0x526040, the cell word 0x681E08 is cleared, field14 gets 0x8000)
 *   rebuilt (hook)
 *
 *   UnloadPassengers (0x470380, thiscall, ret 0): every passenger leaves the entity, the last one first. Each gets two tasks (types 0x19 and 0x11/0xD, vtable 0x5C2524) at the position one hex step from the entity's position (the step table 0x66E70C, indexed by (heading + 3) % 6); the list is emptied, the flags word becomes (flags & 0xFFF3) | 0x02, and the words +0x78, +0x7C, +0x80 become 0x3E7, 3, 0x3E7. The EH frame (handler 0x5B4560) has no try block and its cleanups only store the vtable 0x5C2524 (0x41A220), so the rebuild has none. The destroy 0x4705D0 is a bare ret and is not called. Checked: the disassembly and the stack check only; the 0x470380 hook has not been seen to run in a load.
 *
 *   DetachAllObservers (0x46EC80, thiscall, ret 0; vtable slot 4): the observers get a record {0x5C2524, 9, 0, id, byte +0x25, 0} through NotifyObjectIdsSlot20 (0x47A240), the list is cleared (NotifyObjectIdsAndClear, 0x47A160), the trace line is written (S4R_Trace, 0x4F69B0) and FlyingEntityBuckets::RemoveCounted runs on the global at 0x732BC0. The EH frame (handler 0x5B4408) has FuncInfo nTryBlocks 0 and one cleanup (0x5B4400: lea ecx; jmp 0x41A220, the record's vtable store), so the rebuild has no frame. Not run; checked by reading only.
 *   The original's EH frame (fs:[0], handler 0x5B4538) has no try block and its one cleanup (0x46FAE0) is a bare ret, so the rebuild has no frame; an exception from the insert still propagates. Checked: checkrets 2185 hooks, 0 mismatches; a direct load (10 s): 2185 of 2185 installed, normal exit. The function did not log in that load, so it is verified by reading and the stack check only.
 */

/* game/objects/IFlyingEntity.cpp - IFlyingEntity::AddPassenger (0x470230): the flying entity takes a settler on board.
   The original has an EH frame (fs:[0], handler 0x5B4538) with no try block; its only cleanup (state 0, while the list
   inserts) is 0x46FAE0, a bare ret, so the rebuilt function has no frame. An exception from the insert still propagates. */
#include "msvc6_list.h"
#include "game/CellOffsetTable.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* the step table of UnloadPassengers: 6 entries of 4 bytes, the signed (dx, dy) of a hex step in the first two bytes (a guess for the
   hex neighbours; entries of the spiral table, index -5..5) */
static inline uintptr_t FlyingStepTable() { return reinterpret_cast<uintptr_t>(::game::CellOffsetTable::Spiral() + 0x20); }

/* 0x470230 (thiscall; see IFlyingEntity.hpp) */
bool IFlyingEntity::AddPassenger(uint32_t id)
{
    ObjectBase *settler = CObjectList::Instance()[id];
    if (settler == nullptr || settler->kind != ObjectKind::Settler || (uint32_t)settler->HasFlag(ObjectFlags::OutOfAction))
        return false;

    /* the list search: an entry with this id stops the insert (the loop of the original reads the count as (last - first) / 12) */
    bool listed = false;
    unsigned count = passengers.Size();
    for (unsigned i = 0; i < count; i++) {
        if (passengers.first[i].id == id) {
            listed = true;
            break;
        }
    }
    if (!listed) {
        FlyingPassenger entry;
        entry.serial = (uint32_t)settler->serial;
        entry.id = id;
        entry.kindWord = (uint32_t)settler->type;
        passengers.PushBack(entry); /* 0x4705E0 (the fill insert at the end, one element) */
    }

    /* the settler leaves its walk, its cell word is cleared, and it is marked as taken (field14 bit 0x8000) */
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler)); /* 0x526040 */
    uint32_t cell = settler->CellIndex();                                                  /* 0x472930 */
    ::game::map::Landscape::Get().CellWords()[cell] = 0;
    settler->AddFlag(ObjectFlags::Held);

    /* the flags word: bit 0x02 cleared, bit 0x04 set, and bit 0x08 too when the three words are zero (the original stores both) */
    uint16_t value = (uint16_t)((flags & 0xFFFDu) | 0x04u);
    flags = value;
    if (field78 == 0 && field7C == 0 && field80 == 0)
        flags = (uint16_t)(value | 0x08u);
    return true;
}

/* 0x470380 (thiscall; see IFlyingEntity.hpp). The original's EH frame (fs:[0], handler 0x5B4560) has no try block; its two
   cleanups only store the vtable 0x5C2524 into the task record (0x41A220), so the rebuilt function has no frame. The list is
   emptied with a pop of the last element per passenger, as the original does; its destroy (0x4705D0) is a bare ret and is
   not called. The settler's handler may change the list, so the last element is read again after each pass. */
void IFlyingEntity::UnloadPassengers()
{
    while (passengers.Size() != 0) {
        const FlyingPassenger entry = passengers.last[-1];
        ObjectBase *settler = CObjectList::Instance()[entry.id];
        if (settler != nullptr && settler->kind == ObjectKind::Settler && (uint32_t)settler->serial == entry.serial) {
            /* the step: (heading + 3) % 6 with a signed heading (idiv truncates), an index of the table at 0x66E70C */
            const int index = (static_cast<int8_t>(heading) + 3) % 6;
            const int8_t *step = reinterpret_cast<const int8_t *>(FlyingStepTable()) + index * 4;
            const int dx = step[0];
            const int dy = step[1];

            /* the new position: the low word gets dx, the high word gets dy, and the low word is not wrapped */
            const game::map::MapPosition at(pos);
            const int hi = at.Y();
            const int lo = at.X();
            uint32_t newPos = (uint32_t)(hi + dy) << 16;
            newPos += (uint32_t)(lo + dx);

            game::tasks::CEntityEvent leave(0x19, 0, 0, static_cast<int>(newPos), 0);
            game::tasks::CEntityEvent carry(0x11, 0xD, 0, static_cast<int>(newPos), 0);
            settler->CallPostEvent(&leave);
            settler->CallPostEvent(&carry);
        }
        passengers.last -= 1; /* the element is removed in every case */
    }
    passengers.last = passengers.first; /* the list is empty (the destroy 0x4705D0 of the original is a no-op) */

    /* the flags word: bits 0x04 and 0x08 cleared, bit 0x02 set; the three words are timers (0x3E7 frames, 3, 0x3E7) of the original */
    flags = (uint16_t)((flags & 0xFFF3u) | 0x02u);
    field78 = 0x3E7;
    field7C = 3;
    field80 = 0x3E7;
}

/* 0x46EC80 (thiscall, no arguments; ret 0; vtable slot 4; see IFlyingEntity.hpp). The original's EH frame (handler 0x5B4408) has no
   try block: its state 0 covers the two observer calls, and its only cleanup stores the vtable 0x5C2524 into the record (0x41A220,
   which has no other effect), so the rebuild has no frame. The byte +0x25 and the word +8 are read before the observer calls for the
   record; the trace and the bucket removal read the word +8 again after them, as the original does. */
void IFlyingEntity::DetachAllObservers()
{
    game::tasks::CEntityEvent record(9, 0, static_cast<int>(id), static_cast<int>(byte25), 0);
    NotifyObjectIdsSlot20(&objectIdList54, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&record))); /* 0x47A240 */
    NotifyObjectIdsAndClear(&objectIdList54);                                                             /* 0x47A160 */

    S4R_Trace("FlyingEntity: DetachAllObservers for ID %i called!", static_cast<int>(id));         /* 0x4F69B0 */
    FlyingEntityBuckets::Instance().RemoveCounted(id);                                   /* 0x46F540 */
}

}

bool CC_THISCALL S4R_IFlyingEntity_AddPassenger(game::simulation::IFlyingEntity *self, uint32_t id)
{
    auto result = self->AddPassenger(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_IFlyingEntity_UnloadPassengers(game::simulation::IFlyingEntity *self)
{
    self->UnloadPassengers();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_IFlyingEntity_DetachAllObservers(game::simulation::IFlyingEntity *self)
{
    self->DetachAllObservers();
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC00 (thiscall, two stack arguments: x and y, the low words of the arguments; ret 8). The second call of the original is
   0x470C70 (ObjectBase::RegisterForLogicUpdate). */
void game::simulation::IFlyingEntity::SetTarget(uint32_t x, uint32_t y)
{
    flags = static_cast<uint16_t>(flags | 1);
    targetX = static_cast<uint16_t>(x);
    targetY = static_cast<uint16_t>(y);
    RegisterForLogicUpdate(1); /* 0x470C70 */
}

void CC_THISCALL S4R_IFlyingEntity_SetTarget(game::simulation::IFlyingEntity *self, uint32_t x, uint32_t y)
{
    self->SetTarget(x, y);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x46E990 (thiscall, no arguments; ret 0): the destructor body (see IFlyingEntity.hpp). The list at +0x54 is emptied (each
   node erased through MsvcListHead::Erase, which is rebuilt at 0x420500, then the head is freed). The task records and
   ObjectBase::Destruct (0x472570) follow in ~IAnimatedEntity. The original's EH frame (handler 0x5B43C8) is not reproduced. */
game::simulation::IFlyingEntity::~IFlyingEntity()
{
    msvc6::MsvcListNode *const sentinel = objectIdList54.head;
    msvc6::MsvcListNode *node = sentinel->next;
    while (node != sentinel) {
        msvc6::MsvcListNode *const next = node->next;
        msvc6::MsvcListNode *out = nullptr;
        objectIdList54.Erase(&out, node);
        node = next;
    }
    game_delete(sentinel);
    objectIdList54.head = nullptr;
    objectIdList54.size = 0;
}

void CC_THISCALL S4R_IFlyingEntity_DestructBody(game::simulation::IFlyingEntity *self)
{
    self->IFlyingEntity::~IFlyingEntity();
    S4R_NO_TAIL_JUMP();
}

/* 0x46E970 (thiscall, one stack argument: the flags; ret 4): the scalar deleting destructor; the block is freed with bit 0 of
   the flags */
game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ScalarDeleting(game::simulation::IFlyingEntity *self, uint32_t flags)
{
    self->IFlyingEntity::~IFlyingEntity();
    if ((flags & 1u) != 0)
        game::simulation::IFlyingEntity::operator delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x46EC40 (thiscall, one argument; ret 4): virtual slot 16. The id leaves the list at +0x54, then virtual slot 30 gets it. */
void game::simulation::IFlyingEntity::EntitySlot16(int value)
{
    Walkers().RemoveIdAndNotify(static_cast<uint32_t>(value));
    Slot30(static_cast<uint32_t>(value));
}

/* 0x46EC20 (thiscall, one argument: the id; ret 4): virtual slot 28. The list at +0x54 gets the id, and the value is the word
   +8 of this */
void game::simulation::IFlyingEntity::AddToWalkerList(uint32_t walkerId)
{
    const uint32_t value = id;
    Walkers().AppendIdAndNotify(value, walkerId);
}

/* 0x46EC60 (thiscall, one argument; ret 4): virtual slot 29. The list at +0x54 gets NotifyEach with the argument. */
void game::simulation::IFlyingEntity::NotifyWalkers(uint32_t value)
{
    Walkers().NotifyEach(value);
}

/* 0x46EB10 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (see IFlyingEntity.hpp). */
void game::simulation::IFlyingEntity::Dump(io::stream::TextWriter &os)
{
    IAnimatedEntity::WriteSaveRecord(os); /* 0x470B10 */
    WriteObjectIds(&objectIdList54, os);
    os << ' ' << 1u << ' ' << ' ' << static_cast<int>(static_cast<int8_t>(heading)) << ' ' << ' ' << static_cast<unsigned>(effectKind)
       << ' ' << ' ' << static_cast<unsigned>(effectEntry) << ' ' << ' ' << static_cast<uint16_t>(targetX) << ' ' << ' '
       << static_cast<uint16_t>(targetY) << ' ' << ' ' << static_cast<short>(flags) << ' ';
}

void CC_THISCALL S4R_IFlyingEntity_Dump(game::simulation::IFlyingEntity *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

namespace {
/* the event sender of the original: the object at +0x24 of the CLogic at 0xA32A28 (CManakopter.cpp uses the same offset) */
void *EventSenderObject()
{
    return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
}
} /* namespace */

/* 0x46E880 (thiscall, four stack arguments: id, kind, lo, hi; ret 0x10; see IFlyingEntity.hpp). The listing's EH state byte
   only guards the construction; the frame is not reproduced. */
game::simulation::IFlyingEntity::IFlyingEntity(int32_t newId, uint32_t effect, uint32_t lo, uint32_t hi)
    : IAnimatedEntity(newId)
{
    /* the low byte of the id is the allocator byte of the event array (+0x34) and of the list at +0x54 */
    const uint8_t allocByte = static_cast<uint8_t>(newId);
    animationFrame = 0;
    byte25 = 0;
    graphicsJob = 0;
    word28 = 0;
    word2A = 0;
    lastStepTick = 0;
    logicUpdateSlot = -1;
    events.alloc = allocByte;
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;

    /* the list head of the object id list: a self-linked node of 0xC bytes, size 0 */
    msvc6::MsvcListNode *node = static_cast<msvc6::MsvcListNode *>(msvc6::OperatorNew(0xCu));
    node->next = node;
    node->prev = node;
    objectIdList54.allocByte = allocByte;
    objectIdList54.head = node;
    objectIdList54.size = 0;

    heading = static_cast<game::map::Heading>(0);
    flags = 2;
    ObjectBase::flags |= static_cast<ObjectFlags>(0x8000u);
    kind = ObjectKind::FlyingEntity;
    effectKind = effect;
    targetX = static_cast<uint16_t>(lo);
    targetY = static_cast<uint16_t>(hi);

    /* the sender's slot 10 gives the entry at +0x48 for (kind, lo, hi); thiscall, the callee pops its three arguments */
    void *sender = EventSenderObject();
    effectEntry = static_cast<game::CEffects *>(sender)->CallAddEntry(effect, lo, hi);
}

/* the hook entry for 0x46E880 (thiscall: the flying entity in ecx; four stack arguments: id, kind, lo, hi; ret 0x10) */
void CC_THISCALL S4R_IFlyingEntity_ConstructBase(game::simulation::IFlyingEntity *self, int32_t id, uint32_t kind, uint32_t lo, uint32_t hi)
{
    ::new (self) game::simulation::IFlyingEntity(id, kind, lo, hi);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EA50 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see IFlyingEntity.hpp). The
   original's frame has two unwind actions: the base's destructor (~IAnimatedEntity here) and the list's free body (0x41EE10 in
   the exe; msvc6::List::Destroy here). The reads do not throw (the stream operators set their failbit only). */
game::simulation::IFlyingEntity::IFlyingEntity(io::stream::TextReader &stream)
    : IAnimatedEntity(stream)
{
    /* the list at +0x54 has the layout of ObjectIdList (the sentinel at +4, the count at +8) */
    Walkers().Load(stream); /* 0x47A340 */
    msvc6::UnwindGuard onListThrow([this] { reinterpret_cast<msvc6::List<uint32_t> *>(&objectIdList54)->Destroy(); });

    unsigned version = 0;
    stream >> (&version);
    if (version == 1) {
        short headingWord = 0;
        stream >> (&headingWord);
        heading = static_cast<game::map::Heading>(static_cast<uint8_t>(headingWord));
        stream >> (&effectKind);
        stream >> (&effectEntry);
        stream >> (&targetX);
        stream >> (&targetY);
        short flagsWord = 0;
        stream >> (&flagsWord);
        flags = static_cast<uint16_t>(flagsWord);
    }
    onListThrow.Dismiss();
}

game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ConstructForLoad(game::simulation::IFlyingEntity *self, void *stream)
{
    game::simulation::IFlyingEntity *const result = ::new (self) game::simulation::IFlyingEntity(*static_cast<io::stream::TextReader *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
