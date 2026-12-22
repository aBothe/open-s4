/**
 * @file CManakopter.cpp
 * @brief CManakopter
 * @details
 *   `src/game/objects/CManakopter.cpp` (with `CManakopter.hpp`)
 *   CManakopter::TakeDamage (0x46FE90, virtual slot 8 of 0x5CBBE4). Calls ObjectBase::SubHealth (0x4728D0, rebuilt).
 */
#include "s4.h"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "msvc6_stream.h"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "resources/CSoundManager.hpp"

namespace game::simulation {

/* the threshold global of the manakopter's damage (0x732C68; its name is not known yet) */
#define MANAKOPTER_DAMAGE_THRESHOLD_GLOBAL ((int *)(uintptr_t)0x00732C68)

/* 0x46FE90: an amount above the threshold takes the excess from the health; otherwise 1 is taken */
void CManakopter::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    int threshold = *MANAKOPTER_DAMAGE_THRESHOLD_GLOBAL;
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

/* 0x46F840 (thiscall, one argument, flags; ret 4): virtual slot 2, the scalar deleting destructor. The base destructor 0x46F860
   (not rebuilt, called by address) runs first; bit 0 of flags frees the object with operator delete (0x5AFEF6, cdecl). */
game::simulation::CManakopter *game::simulation::CManakopter::DeletingDestructor(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x0046F860u)(this);
    if (flags & 1u)
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(this);
    return this;
}

game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_DeletingDestructor(game::simulation::CManakopter *self, unsigned flags)
{
    game::simulation::CManakopter *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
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

namespace game::simulation {

/* the event sender: the object at +0x24 of the CLogic at 0xA32A28 (the event manager; CVehicle.cpp uses the same offset) */
static void *EventSender()
{
    return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(CLogic::Current()) + 0x24);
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
        ((uintptr_t (CC_CDECL *)(uintptr_t, uintptr_t, uintptr_t))0x004708E0u)(
            reinterpret_cast<uintptr_t>(end), reinterpret_cast<uintptr_t>(end), reinterpret_cast<uintptr_t>(last));
        ((void (CC_THISCALL *)(void *, uintptr_t, uintptr_t))0x004705D0u)(
            &listHeader, reinterpret_cast<uintptr_t>(last), reinterpret_cast<uintptr_t>(end));
        listEnd = last;
    }

    /* the list is emptied: 0x4708E0 (end, end, begin) gives the new end (begin, as first == last), 0x4705D0 does nothing */
    const uintptr_t begin = reinterpret_cast<uintptr_t>(listBegin);
    const uintptr_t end = reinterpret_cast<uintptr_t>(listEnd);
    const uintptr_t kept = ((uintptr_t (CC_CDECL *)(uintptr_t, uintptr_t, uintptr_t))0x004708E0u)(end, end, begin);
    ((void (CC_THISCALL *)(void *, uintptr_t, uintptr_t))0x004705D0u)(&listHeader, kept, end);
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

}

CC_THISCALL void S4R_CManakopter_Delete(game::simulation::CManakopter *self)
{
    self->Delete();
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
