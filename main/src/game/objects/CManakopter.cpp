/**
 * @file CManakopter.cpp
 * @brief CManakopter
 * @details
 *   `src/game/objects/CManakopter.cpp` (with `CManakopter.hpp`)
 *   CManakopter::TakeDamage (0x46FE90, virtual slot 8 of 0x5CBBE4). Calls ObjectBase::SubHealth (0x4728D0, rebuilt).
 */
#include "s4.h"
#include "game/objects/CManakopter.hpp"
#include "game/objects/ObjectIdList.hpp"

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
    const uint32_t value = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(this) + 0x08);
    reinterpret_cast<game::simulation::ObjectIdList *>(reinterpret_cast<uint8_t *>(this) + 0x54)->AppendIdAndNotify(value, id);
}

void CC_THISCALL S4R_CManakopter_AddToWalkerList(game::simulation::CManakopter *self, uint32_t id)
{
    self->AddToWalkerList(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC70 (thiscall, one argument: the id; ret 4): RemoveIdAndNotify on the walker list at +0x54 */
void game::simulation::CManakopter::RemoveFromWalkerList(uint32_t id)
{
    reinterpret_cast<game::simulation::ObjectIdList *>(reinterpret_cast<uint8_t *>(this) + 0x54)->RemoveIdAndNotify(id);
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
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint16_t flags = *reinterpret_cast<const uint16_t *>(base + 0x50);
    flags = static_cast<uint16_t>((flags & ~0x0002u) | 0x0004u);
    *reinterpret_cast<uint16_t *>(base + 0x50) = flags;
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
    reinterpret_cast<game::simulation::ObjectIdList *>(reinterpret_cast<uint8_t *>(this) + 0x54)->NotifyEach(arg);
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
