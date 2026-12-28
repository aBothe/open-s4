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
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "msvc6.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/EntityConstants.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* the step table of UnloadPassengers: 6 entries of 4 bytes, the signed (dx, dy) of a hex step in the first two bytes (a guess for the
   hex neighbours; the values are read from the game's memory, index -5..5) */
static inline uintptr_t FlyingStepTable() { return EXE_ADDRESS(0x0066E70C); }

/* the task record a settler gets from UnloadPassengers (0x18 bytes); the vtable 0x5C2524 is the entity task of the carry code (see
   CCarrierRole.cpp, a guess: CEntityTask). The first task has type 0x19; the second has type 0x11 and sub-type 0xD. */
struct PassengerTask {
    void *vtbl;  /* +0x00 */
    int type;    /* +0x04 */
    int sub;     /* +0x08 */
    int unused;  /* +0x0C: zero */
    int pos;     /* +0x10: the new position */
    int tail;    /* +0x14: zero */
};
static_assert(sizeof(PassengerTask) == 0x18, "PassengerTask is 0x18 bytes");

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
    static void *const kTaskVtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524));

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

            PassengerTask leave = {kTaskVtable, 0x19, 0, 0, (int)newPos, 0};
            PassengerTask carry = {kTaskVtable, 0x11, 0xD, 0, (int)newPos, 0};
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
    static void *const kRecordVtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524)));

    DetachRecord record = {kRecordVtable, 9, 0, objectId, field25, 0};
    NotifyObjectIdsSlot20(&objectIdList54, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&record))); /* 0x47A240 */
    NotifyObjectIdsAndClear(&objectIdList54);                                                             /* 0x47A160 */

    S4R_Trace("FlyingEntity: DetachAllObservers for ID %i called!", static_cast<int>(objectId));         /* 0x4F69B0 */
    FlyingEntityBuckets::Instance().RemoveCounted(objectId);                                   /* 0x46F540 */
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

/* 0x46EC00 (thiscall, two stack arguments: x and y, the low words of the arguments; ret 8). The original's second call is
   0x470C70 (ObjectBase::RegisterForLogicUpdate, rebuilt), called here at its address since this interface is not an
   ObjectBase. */
void game::simulation::IFlyingEntity::SetTarget(uint32_t x, uint32_t y)
{
    flags = static_cast<uint16_t>(flags | 1);
    targetX = static_cast<uint16_t>(x);
    targetY = static_cast<uint16_t>(y);
    S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(this), 1); /* 0x470C70 */
}

void CC_THISCALL S4R_IFlyingEntity_SetTarget(game::simulation::IFlyingEntity *self, uint32_t x, uint32_t y)
{
    self->SetTarget(x, y);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x46E990 (thiscall, no arguments; ret 0): the destructor body (see IFlyingEntity.hpp). The vtable becomes IFlyingEntity's; the
   list at +0x54 is emptied (each node erased through MsvcListHead::Erase, which is rebuilt at 0x420500, then the head is freed);
   the vtable becomes 0x5C2530's (no virtual call can see it); the task records get the vtable 0x5C2524 and the array is freed;
   then ObjectBase::Destruct (0x472570). The original's EH frame (handler 0x5B43C8) is not reproduced: its cleanups only free and
   store vtables, as in CBuilding::Destruct. */
void game::simulation::IFlyingEntity::DestructBody()
{
    static void *const kFlyingEntityVtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005CB9BCu)));
    static void *const kAnimatedEntityVtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2530u)));
    static void *const kTaskVtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524u)));

    *reinterpret_cast<void **>(this) = kFlyingEntityVtbl;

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

    *reinterpret_cast<void **>(this) = kAnimatedEntityVtbl;

    for (DetachRecord *record = taskRecordsBegin; record != taskRecordsEnd; record++)
        *reinterpret_cast<void **>(record) = kTaskVtbl;
    game_delete(taskRecordsBegin);
    taskRecordsBegin = nullptr;
    taskRecordsEnd = nullptr;
    taskRecordsCapacity = nullptr;

    reinterpret_cast<game::simulation::ObjectBase *>(this)->Destruct();
}

void CC_THISCALL S4R_IFlyingEntity_DestructBody(game::simulation::IFlyingEntity *self)
{
    self->DestructBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x46E970 (thiscall, one stack argument: the flags; ret 4): the scalar deleting destructor (see IFlyingEntity.hpp). The body
   DestructBody runs on this; the block is freed with bit 0 of the flags. */
game::simulation::IFlyingEntity *game::simulation::IFlyingEntity::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        game_delete(this);
    return this;
}

game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ScalarDeleting(game::simulation::IFlyingEntity *self, uint32_t flags)
{
    game::simulation::IFlyingEntity *result = self->ScalarDeleting(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46EB10 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (see IFlyingEntity.hpp). */
void game::simulation::IFlyingEntity::Dump(msvc6::OStream &os)
{
    S4R_MovingEntity_WriteBase(reinterpret_cast<game::simulation::MovingEntity *>(this), &os); /* 0x470B10 */
    WriteObjectIds(&objectIdList54, os);
    os << ' ' << 1u << ' ' << ' ' << static_cast<int>(static_cast<int8_t>(heading)) << ' ' << ' ' << static_cast<unsigned>(effectKind)
       << ' ' << ' ' << static_cast<unsigned>(effectEntry) << ' ' << ' ' << static_cast<uint16_t>(targetX) << ' ' << ' '
       << static_cast<uint16_t>(targetY) << ' ' << ' ' << static_cast<short>(flags) << ' ';
}

void CC_THISCALL S4R_IFlyingEntity_Dump(game::simulation::IFlyingEntity *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

namespace {
/* the event sender of the original: the object at +0x24 of the CLogic at 0xA32A28 (CManakopter.cpp uses the same offset) */
void *EventSenderObject()
{
    return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
}
} /* namespace */

/* 0x46E880 (thiscall, four stack arguments: id, kind, lo, hi; ret 0x10; see IFlyingEntity.hpp). The eax of the original (this) is
   not read: its one caller 0x46F6C0 overwrites it. The listing's EH state byte only guards the construction; the frame is not
   reproduced. The ObjectBase part is made by 0x4724C0 (S4R_ObjectBase_Construct, thiscall, one argument: the id word). */
void game::simulation::IFlyingEntity::ConstructBase(int32_t id, uint32_t effect, uint32_t lo, uint32_t hi)
{
    /* the same address as the original's this (the ObjectBase part of the object) */
    S4R_ObjectBase_Construct(reinterpret_cast<game::simulation::ObjectBase *>(this), id); /* 0x4724C0 */

    vtbl = ANIMATED_ENTITY_VTBL;
    /* the low byte of the id is the allocator byte of the task record array (+0x34) and of the list at +0x54 */
    const uint8_t allocByte = static_cast<uint8_t>(id);
    field24 = 0;
    field25 = 0;
    word26 = 0;
    word28 = 0;
    word2A = 0;
    field2C = 0;
    field30 = 0xFFFFFFFFu;
    taskRecordsAlloc = allocByte;
    taskRecordsBegin = nullptr;
    taskRecordsEnd = nullptr;
    taskRecordsCapacity = nullptr;

    /* the list head of the object id list: a self-linked node of 0xC bytes, size 0 */
    msvc6::MsvcListNode *node = static_cast<msvc6::MsvcListNode *>(msvc6::OperatorNew(0xCu));
    node->next = node;
    node->prev = node;
    objectIdList54.allocByte = allocByte;
    objectIdList54.head = node;
    objectIdList54.size = 0;

    vtbl = (void *)EXE_ADDRESS(0x005CB9BCu);
    heading = static_cast<game::map::Heading>(0);
    flags = 2;
    objectFlags |= 0x8000u;
    kind = static_cast<uint8_t>(ObjectKind::FlyingEntity);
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
    self->ConstructBase(id, kind, lo, hi);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EA50 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see IFlyingEntity.hpp). The original's
   frame has two unwind actions: after the base load the state is 0 and an exception runs IAnimatedEntity::DestructBody (0x40D8B0); after
   the list load the state is 1 and it runs the list's free body (0x41EE10, not rebuilt, called by its address). The reads do not throw
   (the stream operators set their failbit only), so neither action runs in practice; both are kept. Another version than 1 returns
   without reading the rest and without an exception. */
game::simulation::IFlyingEntity *game::simulation::IFlyingEntity::ConstructForLoad(msvc6::IStream &stream)
{
    using ListFreeFn = void(CC_THISCALL *)(void *);
    const auto freeObjectIdList = reinterpret_cast<ListFreeFn>(static_cast<uintptr_t>(EXE_ADDRESS(0x0041EE10u)));

    reinterpret_cast<IAnimatedEntity *>(this)->LoadBase(&stream); /* 0x4709C0 */
    msvc6::UnwindGuard onBaseThrow([this] { reinterpret_cast<IAnimatedEntity *>(this)->DestructBody(); }); /* 0x40D8B0 */

    /* the list at +0x54 has the layout of ObjectIdList (the sentinel at +4, the count at +8) */
    reinterpret_cast<ObjectIdList *>(&objectIdList54)->Load(stream); /* 0x47A340 */
    msvc6::UnwindGuard onListThrow([this, freeObjectIdList] { freeObjectIdList(&objectIdList54); });

    vtbl = (void *)EXE_ADDRESS(0x005CB9BCu);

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
    onBaseThrow.Dismiss();
    return this;
}

game::simulation::IFlyingEntity *CC_THISCALL S4R_IFlyingEntity_ConstructForLoad(game::simulation::IFlyingEntity *self, void *stream)
{
    game::simulation::IFlyingEntity *const result = self->ConstructForLoad(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
