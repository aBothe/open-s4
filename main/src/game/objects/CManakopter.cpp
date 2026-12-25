/**
 * @file CManakopter.cpp
 * @brief CManakopter
 * @details
 *   `src/game/objects/CManakopter.cpp` (with `CManakopter.hpp`)
 *   CManakopter::TakeDamage (0x46FE90, virtual slot 8 of 0x5CBBE4). Calls ObjectBase::SubHealth (0x4728D0, rebuilt).
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "msvc6_stream.h"
#include "msvc6/MsvcListHead.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "resources/CSoundManager.hpp"
#include "game/map/Landscape.hpp"
#include "util/ByteRanges.hpp"

namespace game::simulation {

/* the threshold global of the manakopter's damage (0x732C68; its name is not known yet) */
static int &ManakopterDamageThresholdGlobal() { return GAME_VAR(int, 0x00732C68); }

/* 0x46FE90: an amount above the threshold takes the excess from the health; otherwise 1 is taken */
void CManakopter::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    int threshold = ManakopterDamageThresholdGlobal();
    if (amount > threshold) {
        SubHealth(amount - threshold);
    } else {
        SubHealth(1);
    }
}

/* 0x46F830 (no arguments; ret): virtual slot 0 of CManakopter. Returns the dword at 0x0062C650, which the game sets at start-up
   (it reads 0xFFFFFFFF until then). The global is not named yet, so the method is named after the slot's result. */
uint32_t CManakopter::TypeId()
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(0x0062C650u));
}

/* the operator delete of the original (0x5AFEF6, cdecl, one argument: the block; it is called even when the block is null) */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x46F860 (thiscall, no arguments; ret 0): the destructor body. The parts are taken in the original's order:
     1. the settler list (+0x64) is freed and cleared, and the word +0x6C is zeroed;
     2. the vtable of the flying part (0x5CB9BC);
     3. the walker list (+0x54, an ObjectIdList laid out as MsvcListHead) is emptied node by node through MsvcListHead::Erase
        (0x420500, rebuilt), its sentinel (+0x58) is freed and the count is zeroed;
     4. the vtable 0x5C2530 of the moving part;
     5. the events (+0x34): every record gets the CEntityEvent vtable 0x5C2524, the buffer is freed, and begin, end and the
        capacity become null;
     6. ObjectBase::Destruct (0x472570, rebuilt) runs last.
   The original's EH frame (fs:[0], handler 0x5B44C8; FuncInfo at 0x610F48 with no try block) is not reproduced: it only unwinds
   the destruction of the parts when an exception passes through. The erase of the walker nodes reads the next node before the
   erase, as the original does (the original's out pointer is not read afterwards). */
void CManakopter::DestructBody()
{
    /* 1 */
    OPERATOR_DELETE(listBegin);
    listBegin = nullptr;
    listEnd = nullptr;
    field6C = 0;

    /* 2 */
    vtbl = reinterpret_cast<void *>(0x005CB9BCu);

    /* 3 */
    msvc6::MsvcListHead *const list = reinterpret_cast<msvc6::MsvcListHead *>(&walkers);
    ObjectIdList::Node *const sentinel = walkers.sentinel;
    ObjectIdList::Node *node = sentinel->next;
    while (node != sentinel) {
        ObjectIdList::Node *const following = node->next;
        msvc6::MsvcListNode *outNext = nullptr;
        list->Erase(&outNext, reinterpret_cast<msvc6::MsvcListNode *>(node));
        node = following;
    }
    OPERATOR_DELETE(sentinel);
    walkers.sentinel = nullptr;
    walkers.count = 0;

    /* 4 */
    vtbl = reinterpret_cast<void *>(0x005C2530u);

    /* 5 */
    for (tasks::CEntityEvent *record = events.first; record != events.last; ++record)
        record->vtbl = reinterpret_cast<void *>(0x005C2524u);
    OPERATOR_DELETE(events.first);
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;

    /* 6 */
    ObjectBase::Destruct();
}

}

/* 0x470590 (thiscall, no arguments; ret): virtual slot 5 of CManakopter. Returns 0. */
int game::simulation::CManakopter::ReturnZero()
{
    return 0;
}

/* 0x46EC20 (thiscall, one argument: the id; ret 4): the walker list at +0x54 gets the id, and the value is the word +8 of this */
void game::simulation::CManakopter::AddToWalkerList(uint32_t id)
{
    const uint32_t value = this->id;
    walkers.AppendIdAndNotify(value, id);
}

void CC_THISCALL S4R_CManakopter_AddToWalkerList(game::simulation::CManakopter *self, uint32_t id)
{
    self->AddToWalkerList(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC70 (thiscall, one argument: the id; ret 4): RemoveIdAndNotify on the walker list at +0x54 */
void game::simulation::CManakopter::RemoveFromWalkerList(uint32_t id)
{
    walkers.RemoveIdAndNotify(id);
}

void CC_THISCALL S4R_CManakopter_RemoveFromWalkerList(game::simulation::CManakopter *self, uint32_t id)
{
    self->RemoveFromWalkerList(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC40 (thiscall, one argument; ret 4): virtual slot 16 of CManakopter. RemoveFromWalkerList gets the argument first; then
   virtual slot 30 of this gets it too. */
void game::simulation::CManakopter::Slot16(uint32_t arg)
{
    using ArgFn = void(CC_THISCALL *)(void *, uint32_t);
    RemoveFromWalkerList(arg);
    void *const *vtable = *reinterpret_cast<void *const *const *>(this);
    reinterpret_cast<ArgFn>(vtable[30])(this, arg);
}

void CC_THISCALL S4R_CManakopter_Slot16(game::simulation::CManakopter *self, uint32_t arg)
{
    self->Slot16(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x470570 (thiscall, one argument; ret 4): virtual slot 28. The word at +0x50 loses bit 1 and gains bit 2 (the original's low-byte
   and/or does the same to the word); then AddToWalkerList gets the argument. */
void game::simulation::CManakopter::Slot28(uint32_t arg)
{
    uint16_t flags = flags50;
    flags = static_cast<uint16_t>((flags & ~0x0002u) | 0x0004u);
    flags50 = flags;
    AddToWalkerList(arg);
}

void CC_THISCALL S4R_CManakopter_Slot28(game::simulation::CManakopter *self, uint32_t arg)
{
    self->Slot28(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x46F840 (thiscall, one argument, flags; ret 4): virtual slot 2, the scalar deleting destructor. DestructBody (0x46F860) runs
   first; bit 0 of flags frees the object with operator delete (0x5AFEF6, cdecl). */
game::simulation::CManakopter *game::simulation::CManakopter::DeletingDestructor(unsigned flags)
{
    DestructBody();
    if (flags & 1u)
        msvc6::OperatorDelete(this);
    return this;
}

game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_DeletingDestructor(game::simulation::CManakopter *self, unsigned flags)
{
    game::simulation::CManakopter *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CManakopter_DestructBody(game::simulation::CManakopter *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x46E960 (thiscall, one argument; ret 4): virtual slot 30. The original body is only the return. */
void game::simulation::CManakopter::Slot30(uint32_t arg)
{
    (void)arg;
}

void CC_THISCALL S4R_CManakopter_Slot30(game::simulation::CManakopter *self, uint32_t arg)
{
    self->Slot30(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC60 (thiscall, one argument; ret 4): virtual slot 29. The walker list at +0x54 gets NotifyEach with the argument. */
void game::simulation::CManakopter::NotifyWalkers(uint32_t arg)
{
    walkers.NotifyEach(arg);
}

void CC_THISCALL S4R_CManakopter_NotifyWalkers(game::simulation::CManakopter *self, uint32_t arg)
{
    self->NotifyWalkers(arg);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CManakopter_ReturnZero(game::simulation::CManakopter *self)
{
    auto result = self->ReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CManakopter_TypeId(game::simulation::CManakopter *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of Construct (0x46F6C0, see the member) */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_Construct(game::simulation::CManakopter *self, int id, uint32_t lo, uint32_t hi,
                                                                     uint32_t owner)
{
    game::simulation::CManakopter *const result = self->Construct(id, lo, hi, owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of ConstructForLoad (0x46F940, see the member) */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_ConstructForLoad(game::simulation::CManakopter *self, void *stream)
{
    game::simulation::CManakopter *const result = self->ConstructForLoad(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

namespace game::simulation {

/* the event sender: the object at +0x24 of the CLogic at 0xA32A28 (the event manager; CVehicle.cpp uses the same offset) */
static void *EventSender()
{
    return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(CLogic::Current()) + 0x24);
}

#define CMANAKOPTER_VTBL ((void *)0x005CBBE4)  /* the vtable of CManakopter (the constructor stores it after the base) */

/* 0x46F940 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see the header). The original's frame
   has three unwind actions: after the base load the state is 0 (IFlyingEntity::DestructBody, 0x46E990); after the passenger list is
   set up the state is 1 (the list's free body, 0x4705A0, not rebuilt, called by its address); the state 2 action (0x46FAE0) is a bare ret,
   so it is not run. The allocator byte of the list is the stream slot's low byte in the original: stored as 0 here (uninitialized). */
CManakopter *CManakopter::ConstructForLoad(msvc6::IStream &stream)
{
    using ListFreeFn = void(CC_THISCALL *)(void *);
    const auto freePassengers = reinterpret_cast<ListFreeFn>(static_cast<uintptr_t>(0x004705A0u));

    IFlyingEntity *const flying = reinterpret_cast<IFlyingEntity *>(this);
    flying->ConstructForLoad(stream); /* 0x46EA50 */
    msvc6::UnwindGuard onBaseThrow([flying] { flying->DestructBody(); });

    /* the settler list is the passenger list of the flying entity (+0x60; the same records of 12 bytes) */
    FlyingPassengerList &passengers = flying->passengers;
    passengers.alloc = 0;
    passengers.first = nullptr;
    passengers.last = nullptr;
    passengers.end = nullptr;
    msvc6::UnwindGuard onListThrow([flying, freePassengers] { freePassengers(&flying->passengers); });

    *reinterpret_cast<void **>(this) = CMANAKOPTER_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version != 2)
        game::persistence::ThrowInvalidEntityVersion();

    unsigned settlerCount = 0;
    stream >> (&settlerCount);
    for (unsigned i = 0; i < settlerCount; ++i) {
        int serial = 0;
        int id = 0;
        int kindWord = 0;
        stream >> (&serial);
        stream >> (&id);
        stream >> (&kindWord);
        const FlyingPassenger entry = {static_cast<uint32_t>(serial), static_cast<uint32_t>(id), static_cast<uint32_t>(kindWord)};
        passengers.PushBack(entry);
    }

    stream >> (&eventValue70);
    stream >> (&eventValue74);
    /* +0x78 to +0x90 are read as ints (the original's int reads) */
    int value = 0;
    stream >> (&value);
    field78 = static_cast<uint32_t>(value);
    stream >> (&value);
    field7C = static_cast<uint32_t>(value);
    stream >> (&value);
    field80 = static_cast<uint32_t>(value);
    stream >> (&field84);
    stream >> (&field88);
    stream >> (&value);
    soundHandle8C = static_cast<uint32_t>(value);
    stream >> (&value);
    soundHandle90 = static_cast<uint32_t>(value);

    RegisterIfFlag25(); /* 0x472A70 */
    onListThrow.Dismiss();
    onBaseThrow.Dismiss();
    return this;
}

/* 0x46F6C0 (thiscall, four stack arguments: id, lo, hi, owner; ret 0x10; eax = this). See the header. The base constructor 0x46E880 is
   the IFlyingEntity::ConstructBase member (rebuilt). The EH frame of this constructor is not
   reproduced: it only guards the construction. The sender's slots: 20 (0x50) with (0x6F, eventValue48, 0) and (0x6D, eventValue48, 1),
   21 (0x54) with (eventValue74, -10.0f, -50.0f) and (eventValue70, -10.0f, -50.0f), 14 (0x38) with (eventValue48, 0x3C). The float
   arguments are passed as their bit patterns (0xC1200000, 0xC2480000), as the original pushes them. */
CManakopter *CManakopter::Construct(int id, uint32_t lo, uint32_t hi, uint32_t owner)
{
    using SlotTwentyFn = uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t);
    using SlotTwentyOneFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t);
    using SlotFourteenFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t);
    constexpr uint32_t kMinusTen = 0xC1200000u;   /* -10.0f */
    constexpr uint32_t kMinusFifty = 0xC2480000u; /* -50.0f */

    /* the base constructor is the IFlyingEntity part of this object (the same address; kind 0x6E) */
    reinterpret_cast<IFlyingEntity *>(this)->ConstructBase(id, 0x6Eu, lo, hi);

    /* the list fields: the byte at +0x60 is the low byte of hi, the three dwords after it are zero */
    *reinterpret_cast<uint8_t *>(&listHeader) = static_cast<uint8_t>(hi);
    listBegin = nullptr;
    listEnd = nullptr;
    field6C = 0;
    vtbl = CMANAKOPTER_VTBL;
    playerAndRace = static_cast<uint8_t>((owner << 4) | 3u);

    void *sender = EventSender();
    eventValue74 = reinterpret_cast<SlotTwentyFn>(VFUNC(sender, 20))(sender, 0x6Fu, eventValue48, 0u);
    sender = EventSender();
    eventValue70 = reinterpret_cast<SlotTwentyFn>(VFUNC(sender, 20))(sender, 0x6Du, eventValue48, 1u);
    sender = EventSender();
    reinterpret_cast<SlotTwentyOneFn>(VFUNC(sender, 21))(sender, eventValue74, kMinusTen, kMinusFifty);
    sender = EventSender();
    reinterpret_cast<SlotTwentyOneFn>(VFUNC(sender, 21))(sender, eventValue70, kMinusTen, kMinusFifty);
    sender = EventSender();
    reinterpret_cast<SlotFourteenFn>(VFUNC(sender, 14))(sender, eventValue48, 0x3Cu);

    field78 = 999;
    field7C = 3;
    field80 = 999;
    field84 = -10;
    field88 = -50;
    type = 1;

    /* the health takes the global 0x732C78 when it is below 256 (signed), else 250 */
    const int32_t global = HealthSource();
    health = static_cast<uint8_t>(global < 0x100 ? global : 0xFA);

    flags = static_cast<ObjectFlags>(static_cast<uint32_t>(flags) | 0x02020109u);
    pos = game::map::MapPosition(static_cast<int>((hi << 16) + lo));
    soundHandle8C = 0xFFFFFFFFu;
    soundHandle90 = 0xFFFFFFFFu;

    RegisterIfFlag25();
    RegisterForLogicUpdate(10);
    return this;
}


/* 0x46FD40 (thiscall, no arguments; ret 0): virtual slot 4 of CManakopter (see the header; the name is a guess). The trace
   0x62C69C, then the settler list is walked from its last entry (0x4708E0 and 0x4705D0 are called by address; 0x4705D0 is a
   bare ret 8). The end is re-read after each kill, as the original does. */
void CManakopter::Delete()
{
    using SlotNineFn = void(CC_THISCALL *)(void *, uint32_t);
    using SlotFourFn = void(CC_THISCALL *)(void *, int, int, int, int, int, int, int);

    S4R_Trace(reinterpret_cast<const char *>(0x0062C69Cu), static_cast<int>(id));
    while (listBegin != nullptr && listEnd - listBegin != 0)
    {
        SettlerEntry *last = listEnd - 1;
        const uint32_t serial = last->serial;
        const uint32_t settlerId = last->id;
        ObjectBase *settler = CObjectList::Instance()[settlerId];
        if (settler != nullptr && settler->kind == ObjectKind::Settler && static_cast<uint32_t>(settler->serial) == serial)
            CMapObjectMgr::Current()->Kill(settlerId, 0);

        SettlerEntry *end = listEnd;
        last = end - 1;
        util::CopyTriples(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(end)), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(end)),
                          static_cast<uint32_t>(reinterpret_cast<uintptr_t>(last)));
        /* 0x4705D0 (thiscall, three dwords; ret 8) is a bare ret 8 (3 bytes): it does nothing, so no call is made */
        listEnd = last;
    }

    /* the list is emptied: 0x4708E0 (end, end, begin) gives the new end (begin, as first == last); 0x4705D0 (a bare ret 8) does nothing */
    const uintptr_t begin = reinterpret_cast<uintptr_t>(listBegin);
    const uintptr_t end = reinterpret_cast<uintptr_t>(listEnd);
    const uintptr_t kept = util::CopyTriples(static_cast<uint32_t>(end), static_cast<uint32_t>(end), static_cast<uint32_t>(begin));
    listEnd = reinterpret_cast<SettlerEntry *>(kept);

    /* the event sender gets slot 9 three times: eventValue48, eventValue70, eventValue74 */
    void *sender = EventSender();
    reinterpret_cast<SlotNineFn>(VFUNC(sender, 9))(sender, eventValue48);
    sender = EventSender();
    reinterpret_cast<SlotNineFn>(VFUNC(sender, 9))(sender, eventValue70);
    sender = EventSender();
    reinterpret_cast<SlotNineFn>(VFUNC(sender, 9))(sender, eventValue74);

    /* the sound manager stops the two sounds, each time reading the global (null: nothing) */
    if (resources::CSoundManager::Current() != nullptr)
    {
        resources::CSoundManager::Current()->StopSample(soundHandle90);
        resources::CSoundManager::Current()->StopSample(soundHandle8C);
    }

    /* the sender's slot 4 with seven arguments (the callee takes them off the stack, as the original's caller does not) */
    sender = EventSender();
    const int lo = static_cast<int>(pos.x);
    const int hi = static_cast<int16_t>(pos.y);
    reinterpret_cast<SlotFourFn>(VFUNC(sender, 4))(sender, 0x72, 0x65, lo, hi, 0, 0, 0);

    /* 0x46EC80: the flying entity's slot 4; the manakopter has the fields it reads (+0x08, +0x25, +0x54) */
    reinterpret_cast<IFlyingEntity *>(this)->DetachAllObservers();
}

/* the byte global that the cell flag 4 copies into the health (0x732C78; its name is not known yet) */
static const uint8_t &ManakopterHealthByteGlobal() { return GAME_VAR(const uint8_t, 0x00732C78u); }

/* 0x46FEC0 (thiscall, no arguments; ret 0): virtual slot 25 of CManakopter 0x5CBBE4 (the name is a guess). The x87 code is
   translated one for one: the floats are the int fields converted with fild and rounded with fstp dword.
   The frame has no EH (no fs:[0] in the listing). The calls, in the original's order:
     - the event sender (CLogic::Current()->+0x24, read again before each call, as the original does):
       slot 13 (eventValue48, and the pointers to two unused outputs, x and y), then slot 15, 21, 22, 23
     - ObjectBase::RegisterForLogicUpdate (0x470C70, rebuilt) with 10, 1 or the slot-15 result
     - the old position goes to 0x526060 (cdecl: the object, the old position; called by address, not rebuilt)
     - CSoundManager (0x4F4B00 IsRunning, 0x4F44D0 StopSample, 0x4F35F0 PlaySoundFXAt, all rebuilt) with the handles
       +0x8C and +0x90 and the sound ids 0x63 and 0x64
   The locals x and y are the slot-13 outputs; the sound block at the end reads them, so the step uses nx and ny. */
void CManakopter::Slot25()
{
    using SlotThirteenFn = void(CC_THISCALL *)(void *, uint32_t, uint32_t *, int32_t *, int32_t *, uint32_t *);
    using SlotFifteenFn = uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t);
    using SlotTwentyOneFn = void(CC_THISCALL *)(void *, uint32_t, float, float);
    using SlotTwentyTwoFn = void(CC_THISCALL *)(void *, uint32_t);
    using SlotTwentyThreeFn = bool(CC_THISCALL *)(void *, uint32_t);

    if (HasFlag(ObjectFlags::OutOfAction))
        return;

    /* the slot-13 call: the output at +0x24 and at +0x20 are not read; x (+0x14) and y (+0x10) are */
    uint32_t unusedA = 0;
    uint32_t unusedB = 0;
    int32_t x = 0;
    int32_t y = 0;
    void *sender = EventSender();
    reinterpret_cast<SlotThirteenFn>(VFUNC(sender, 13))(sender, eventValue48, &unusedA, &x, &y, &unusedB);

    /* the new position is y << 16 + x (the word of +0x18 is written, the old one is kept for 0x526060) */
    const uint32_t packed = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    const uint32_t oldPos = static_cast<uint32_t>(static_cast<int>(pos));
    pos = game::map::MapPosition(static_cast<int>(packed));
    S4R_CWalking_UpdateRegistration(reinterpret_cast<game::movement::CWalking *>(this), static_cast<int>(oldPos)); /* 0x526060 */

    const int32_t targetX = static_cast<int32_t>(cellX4C);
    const int32_t targetY = static_cast<int32_t>(cellY4E);

    if (x == targetX && y == targetY)
    {
        /* the position is the target cell */
        if (field84 < -10 || field88 < -50)
        {
            /* +5 on field88, then the sender's slot 21 twice (with the words +0x74 and +0x70) */
            field88 += 5;
            const float f84 = static_cast<float>(field84);
            const float f88 = static_cast<float>(field88);
            sender = EventSender();
            reinterpret_cast<SlotTwentyOneFn>(VFUNC(sender, 21))(sender, eventValue74, f84, f88);
            sender = EventSender();
            reinterpret_cast<SlotTwentyOneFn>(VFUNC(sender, 21))(sender, eventValue70, f84, f88);
            RegisterForLogicUpdate(1);
            flags50 = static_cast<uint16_t>(flags50 & ~0x0001u);
            goto afterSteps;
        }
        RegisterForLogicUpdate(10);
        /* the cell at the new position: when its flag 4 is set, the health takes the byte at 0x732C78 */
        {
            const uint32_t cellX = packed & 0xFFFFu;
            const int32_t rowY = static_cast<int32_t>(packed) >> 16;
            const int32_t width = game::map::Landscape::Get().Size();
            const uintptr_t cellAddr = reinterpret_cast<uintptr_t>(game::map::Landscape::Get().CellFlags())
                                       + (static_cast<uint32_t>(rowY) * static_cast<uint32_t>(width)) + cellX;
            if ((*reinterpret_cast<const uint8_t *>(cellAddr) & 4u) != 0)
                health = ManakopterHealthByteGlobal();
        }
        goto afterSteps;
    }

    if (field84 > -10 || field88 > -200)
    {
        /* -5 on field88, then the sender's slot 21 twice (with the words +0x74 and +0x70) */
        field88 -= 5;
        const float f84 = static_cast<float>(field84);
        const float f88 = static_cast<float>(field88);
        sender = EventSender();
        reinterpret_cast<SlotTwentyOneFn>(VFUNC(sender, 21))(sender, eventValue74, f84, f88);
        sender = EventSender();
        reinterpret_cast<SlotTwentyOneFn>(VFUNC(sender, 21))(sender, eventValue70, f84, f88);
        RegisterForLogicUpdate(1);
        goto afterSteps;
    }

    /* the position is not the target: one cell towards it in each axis (dx, dy = 1 when the position is not above the
       target, -1 when it is; 0 when equal) */
    {
        int32_t dy = 0;
        int32_t dx = 0;
        if (y != targetY)
            dy = (y <= targetY) ? 1 : -1;
        if (x != targetX)
            dx = (x <= targetX) ? 1 : -1;
        const int32_t nx = x + dx;
        const int32_t ny = y + dy;
        sender = EventSender();
        const uint32_t result = reinterpret_cast<SlotFifteenFn>(VFUNC(sender, 15))(
            sender, eventValue48, static_cast<uint32_t>(nx), static_cast<uint32_t>(ny), 0u);
        sender = EventSender();
        reinterpret_cast<SlotTwentyTwoFn>(VFUNC(sender, 22))(sender, eventValue74);
        sender = EventSender();
        reinterpret_cast<SlotTwentyTwoFn>(VFUNC(sender, 22))(sender, eventValue70);
        if (result != 0)
            RegisterForLogicUpdate(static_cast<int>(result));
    }

afterSteps:
    /* the sender's slot 23 answers whether the step is done; the sounds follow */
    sender = EventSender();
    const bool busy = reinterpret_cast<SlotTwentyThreeFn>(VFUNC(sender, 23))(sender, eventValue70);
    auto *sound = resources::CSoundManager::Current();

    if (!busy)
    {
        if (sound->IsRunning(soundHandle8C))
        {
            sound->StopSample(soundHandle8C);
            soundHandle8C = 0xFFFFFFFFu;
        }
        if (sound->IsRunning(soundHandle90))
        {
            sound->StopSample(soundHandle90);
            soundHandle90 = 0xFFFFFFFFu;
        }
        return;
    }

    if ((flags50 & 1u) != 0)
    {
        /* the sound 0x63 (not looping) plays at the position unless the one in +0x90 still runs */
        if (!sound->IsRunning(soundHandle90))
        {
            sound->StopSample(soundHandle8C);
            soundHandle8C = 0xFFFFFFFFu;
            soundHandle90 = sound->PlaySoundFXAt(0x63u, x, y, 0);
        }
        return;
    }

    /* the sound 0x64 (looping) plays at the position unless the one in +0x8C still runs */
    if (sound->IsRunning(soundHandle8C))
        return;
    sound->StopSample(soundHandle90);
    soundHandle90 = 0xFFFFFFFFu;
    soundHandle8C = sound->PlaySoundFXAt(0x64u, x, y, 1);
}

}

CC_THISCALL void S4R_CManakopter_Delete(game::simulation::CManakopter *self)
{
    self->Delete();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CManakopter_Slot25(game::simulation::CManakopter *self)
{
    self->Slot25();
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

static_assert(sizeof(CManakopter::SettlerEntry) == 12, "the settler list entries are 12 bytes");

/* 0x46FAF0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (see CManakopter.hpp). The writes are
   the original's operator<< calls, each item as ' ' value ' '. The count is the number of settler entries (signed division of
   the list's byte span by 12) and is written unsigned; the entries are written as int. */
void CManakopter::Dump(msvc6::OStream &os)
{
    reinterpret_cast<IFlyingEntity *>(this)->Dump(os);
    os << ' ' << 2u << ' ';
    const int entryCount = listBegin ? static_cast<int>(listEnd - listBegin) : 0;
    os << ' ' << static_cast<unsigned>(entryCount) << ' ';
    for (int i = 0; i < entryCount; ++i) {
        const SettlerEntry &entry = listBegin[i];
        os << ' ' << static_cast<int>(entry.serial) << ' ';
        os << ' ' << static_cast<int>(entry.id) << ' ';
        os << ' ' << static_cast<int>(entry.field08) << ' ';
    }
    os << ' ' << eventValue70 << ' ';
    os << ' ' << eventValue74 << ' ';
    os << ' ' << static_cast<int>(field78) << ' ';
    os << ' ' << static_cast<int>(field7C) << ' ';
    os << ' ' << static_cast<int>(field80) << ' ';
    os << ' ' << static_cast<int>(field84) << ' ';
    os << ' ' << static_cast<int>(field88) << ' ';
    os << ' ' << static_cast<int>(soundHandle8C) << ' ';
    os << ' ' << static_cast<int>(soundHandle90) << ' ';
}

} /* namespace game::simulation */

/* the hook entry of CManakopter::Dump (0x46FAF0, thiscall, one argument; ret 4; virtual slot 1) */
void CC_THISCALL S4R_CManakopter_Dump(game::simulation::CManakopter *self, msvc6::OStream *stream)
{
    self->Dump(*stream);
    S4R_NO_TAIL_JUMP();
}
