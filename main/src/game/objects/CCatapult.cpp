/**
 * @file CCatapult.cpp
 * @brief CCatapult (RTTI, primary vtable 0x5C9D58, derived from CVehicle)
 * @details
 *   Partial: virtual slots 31 (0x463DD0), 34 (0x463DE0) and 57 (0x463800). The mixin sub-object at +0xB0 is in
 *   CCatapultMixin.cpp. The rest of the class (the constructor 0x463700, slots 1 to 5, 27, 33, 35, 36, 47, 56 and the
 *   others) is not rebuilt yet.
 */

#include "msvc6.h"
#include "s4.h"
#include "game/objects/CCatapult.hpp"
#include "game/objects/CPile.hpp"

namespace game::simulation {

/* 0x463DD0 (thiscall, one argument, not read; ret 4): virtual slot 31 */
void CCatapult::ClearIndex(uint32_t unusedA)
{
    (void)unusedA;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xCC) = 0;
}

/* 0x463DE0 (thiscall, two arguments, not read; ret 8): virtual slot 34 */
void CCatapult::ClearIndexWithArgs(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xCC) = 0;
}

/* 0x463800 (thiscall, no arguments; ret 0; returns 4): virtual slot 57 */
int CCatapult::ConstantFour()
{
    return 4;
}

/* 0x463810 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the deleting destructor. The base body
   0x463830 stores the catapult vtable 0x5C9D58 and the mixin vtable 0x5C9D40 at +0xB0, then jumps to CVehicle::DestroyBase
   (0x469250); here the stores are written out and DestroyBase is called. Bit 0 of the flags frees the object. */
CCatapult *CCatapult::DeletingDestructor(uint32_t flags)
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C9D58);
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xB0) = reinterpret_cast<void *>(0x005C9D40);
    DestroyBase();
    if ((flags & 1u) != 0) {
        ((void (CC_CDECL *)(void *))0x005AFEF6)(this);
    }
    return this;
}

}

CC_THISCALL void S4R_CCatapult_ClearIndex(game::simulation::CCatapult *self, uint32_t unusedA)
{
    self->ClearIndex(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

CC_THISCALL void S4R_CCatapult_ClearIndexWithArgs(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB)
{
    self->ClearIndexWithArgs(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

CC_THISCALL int S4R_CCatapult_ConstantFour(game::simulation::CCatapult *self)
{
    return self->ConstantFour();
}

/* 0x463B30 (thiscall, no arguments; ret 0): see CCatapult.hpp. */
void game::simulation::CCatapult::LoadFromNeighbourPile()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    if (self[0xC8] == 0) {
        return;
    }
    uint8_t *block = *reinterpret_cast<uint8_t *const *>(self + 0x60);
    const uint32_t capacity = *reinterpret_cast<const uint32_t *>(block + 0x54);
    if (static_cast<uint32_t>(self[0x6B]) >= capacity) {
        return;
    }
    const uint32_t id = FindOwnedNeighbour();
    if (id == 0) {
        return;
    }
    void *pileObj = *reinterpret_cast<void *const *>(0x00738A4C + 4 * id);
    uint8_t *pile = reinterpret_cast<uint8_t *>(pileObj);
    const int32_t freeCount = static_cast<int32_t>(pile[0x45]) - static_cast<int32_t>(pile[0x46]);
    const int32_t constant = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
    int32_t take = constant * freeCount;
    const int32_t room = static_cast<int32_t>(capacity) - static_cast<int32_t>(self[0x6B]);
    const int32_t divisor = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
    int32_t count = take / divisor;
    if (take > room) {
        const int32_t divisor2 = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
        count = room / divisor2;
    }
    reinterpret_cast<game::simulation::CPile *>(pileObj)->TakeAmount(count);
    const int32_t scale = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
    self[0x6B] = static_cast<uint8_t>(self[0x6B] + static_cast<uint8_t>(scale * count));
}

/* 0x4643B0 (thiscall, two arguments, not read; ret 8): virtual slot 35, see CCatapult.hpp. The loop variable of the original
   is the remainder of the byte at +0x44 modulo 6, so the next step counts from the remainder (kept as it is). */
uint32_t game::simulation::CCatapult::FindNeighbourCell(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const int32_t start = static_cast<int8_t>(self[0x44]);
    const int32_t bound = start + 6;
    const uint32_t packed = *reinterpret_cast<uint32_t *>(self + 0x18);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int8_t *ring = reinterpret_cast<const int8_t *>(0x66E6ECu);
    int32_t esi = start;
    do {
        esi = esi % 6;
        const int32_t r = (esi + 3) % 6;
        const int32_t idx = 2 * r + 8;
        const int32_t dx = ring[idx * 4];
        const int32_t dy = ring[idx * 4 + 1];
        const int32_t nx = x + dx;
        const int32_t ny = y + dy;
        const uint32_t width = *reinterpret_cast<uint32_t *>(0x6829A8u);
        const uint16_t *grid = *reinterpret_cast<uint16_t **>(0x681E08u);
        const uint16_t cell = grid[static_cast<int32_t>(width) * ny + nx];
        bool found = true;
        if (cell != 0) {
            const uint8_t *obj = *reinterpret_cast<uint8_t **>(0x738A4Cu + 4u * cell);
            if (obj[0xA] == 0) {
                found = false;
            }
        }
        if (found) {
            return (static_cast<uint32_t>(ny) << 16) + static_cast<uint32_t>(nx);
        }
        esi = esi + 1;
    } while (esi < bound);
    return 0;
}

void CC_THISCALL S4R_CCatapult_LoadFromNeighbourPile(game::simulation::CCatapult *self)
{
    self->LoadFromNeighbourPile();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CCatapult_FindNeighbourCell(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB)
{
    const uint32_t result = self->FindNeighbourCell(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

/* 0x463910 (thiscall, no arguments; ret 0): virtual slot 3, see CCatapult.hpp. The mixin's slot 0 gets the mixin as ecx and three
   stack arguments (this, the dword at +0xBC, the dword at +0xC0); the callee pops them (ret 12). */
void game::simulation::CCatapult::Slot3()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    void *mixin = self + 0xB0;
    const uint32_t arg2 = *reinterpret_cast<uint32_t *>(self + 0xBC);
    const uint32_t arg3 = *reinterpret_cast<uint32_t *>(self + 0xC0);
    ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixin, 0))(mixin, this, arg2, arg3);
    SetTypeRecordAndRegister();
}

void CC_THISCALL S4R_CCatapult_Slot3(game::simulation::CCatapult *self)
{
    self->Slot3();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x463FE0 (thiscall, no arguments; ret 0): virtual slot 47, see CCatapult.hpp. */
void game::simulation::CCatapult::Slot47()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    ApplyRecord(nullptr);
    void *mixin = self + 0xB0;
    const uint8_t count = self[0x6C];
    uint8_t *entry = nullptr;
    if (count != 0) {
        entry = *reinterpret_cast<uint8_t **>(self + 0x8C) + 24 * count - 24;
    }
    if (entry == nullptr) {
        ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixin, 0))(mixin, this, 0xFFFFFFFFu, 0u);
    } else {
        const uint8_t kind = entry[4];
        if (kind == 6 || kind == 7 || kind == 8) {
            int16_t *wa = reinterpret_cast<int16_t *>(entry + 0xA);
            int16_t *wc = reinterpret_cast<int16_t *>(entry + 0xC);
            if (kind == 8 && (*wc < 0 || *wa < 0)) {
                const uint32_t packed = *reinterpret_cast<uint32_t *>(self + 0x18);
                *wa = static_cast<int16_t>(packed & 0xFFFFu);
                *wc = static_cast<int16_t>(static_cast<int32_t>(packed) >> 16);
            }
            const uint32_t pos = static_cast<uint32_t>((static_cast<int32_t>(*wc) << 16) + static_cast<int32_t>(*wa));
            const uint32_t flag = (kind == 6) ? 0x200000u : 0x100000u;
            ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixin, 0))(mixin, this, pos, flag);
        } else {
            ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixin, 0))(mixin, this, 0xFFFFFFFFu, 0u);
        }
    }
    ((void(CC_THISCALL *)(void *))VFUNC(this, 36))(this);
}

void CC_THISCALL S4R_CCatapult_Slot47(game::simulation::CCatapult *self)
{
    self->Slot47();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

CC_THISCALL game::simulation::CCatapult *S4R_CCatapult_DeletingDestructor(game::simulation::CCatapult *self, uint32_t flags)
{
    game::simulation::CCatapult *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}
