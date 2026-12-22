/**
 * @file CCatapult.cpp
 * @brief CCatapult (RTTI, primary vtable 0x5C9D58, derived from CVehicle)
 * @details
 *   Partial: virtual slots 2, 3, 5, 27, 31 (0x463DD0), 33, 34 (0x463DE0), 35, 36, 47, 56 and 57 (0x463800), and the
 *   constructor 0x463700 (rebuilt, not hooked yet). The mixin sub-object at +0xB0 is in CCatapultMixin.cpp. Not
 *   rebuilt: slot 1 (a debug print).
 */

#include "msvc6.h"
#include "s4.h"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/objects/CCatapult.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CSettler.hpp"
#include "game/CObjectList.hpp"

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
/* 0x463830 (thiscall, no arguments; ret 0): DtorBody, the base body. The vtable 0x5C9D58 at +0, the mixin vtable 0x5C9D40 at +0xB0,
   then DestroyBase (the original's jump to 0x469250). */
void CCatapult::DtorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C9D58);
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xB0) = reinterpret_cast<void *>(0x005C9D40);
    DestroyBase();
}

CCatapult *CCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if ((flags & 1u) != 0) {
        ((void (CC_CDECL *)(void *))0x005AFEF6)(this);
    }
    return this;
}

/* 0x463700 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor, see CCatapult.hpp. The original's SEH
   frame is not reproduced (C++ EH is left out): its unwind action for an exception after the base constructor is the
   CVehicle::DestroyBase path (0x5B3DC0 -> 0x45FA80 on this). */
CCatapult *CCatapult::Construct(int32_t id, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6,
                                uint32_t runSlot47Flag)
{
    /* base constructor 0x46DEA0 (thiscall, ret 0x1C): the same seven arguments in the same order */
    ((void(CC_THISCALL *)(void *, int32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))0x0046DEA0)(
        this, id, arg2, arg3, arg4, arg5, arg6, runSlot47Flag);

    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint8_t *mixin = self + 0xB0;   /* the CCatapultMixin sub-object (lea edi, [esi+0xB0]) */

    /* mixin constructor 0x47B320 (CWarriorBehavior::Construct, hooked; thiscall, no arguments; ret 0) */
    ((void *(CC_THISCALL *)(void *))0x0047B320)(mixin);

    *(self + 0xC8) = 1;                                              /* the byte at +0xC8 (not named yet) */
    *reinterpret_cast<uint32_t *>(self + 0xCC) = 0;                  /* the target index */
    *reinterpret_cast<uint32_t *>(self + 0xD0) = 0;                  /* the counter Slot36 compares with the clock */
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C9D58);
    *reinterpret_cast<void **>(mixin) = reinterpret_cast<void *>(0x005C9D40);

    /* mixin init 0x47B350 (CWarriorBehavior::Init, hooked; thiscall, three arguments: the object, -1, 0; ret 0xC) */
    ((void(CC_THISCALL *)(void *, void *, int32_t, uint32_t))0x0047B350)(mixin, this, -1, 0u);

    /* the low byte of the seventh argument (test bl, bl in the original) */
    if ((runSlot47Flag & 0xFFu) == 0) {
        Slot47();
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

game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_Construct(game::simulation::CCatapult *self, int32_t id, uint32_t arg2, uint32_t arg3,
                                                                 uint32_t arg4, uint32_t arg5, uint32_t arg6, uint32_t runSlot47Flag)
{
    self->Construct(id, arg2, arg3, arg4, arg5, arg6, runSlot47Flag);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0x1C of this function */
    return self;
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
    game::simulation::ObjectBase *pileObj = game::simulation::CObjectList::Instance()[id];
    game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(pileObj);
    const int32_t freeCount = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->byte46);
    const int32_t constant = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
    int32_t take = constant * freeCount;
    const int32_t room = static_cast<int32_t>(capacity) - static_cast<int32_t>(self[0x6B]);
    const int32_t divisor = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
    int32_t count = take / divisor;
    if (take > room) {
        const int32_t divisor2 = ((int32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
        count = room / divisor2;
    }
    pile->TakeAmount(count);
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
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[cell];
            if (obj->kind == game::simulation::ObjectKind::None) {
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

/* 0x463AA0 (thiscall, no arguments; ret 0): see CCatapult.hpp. */
uint32_t game::simulation::CCatapult::RatioTableEntry()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint8_t *rec = *reinterpret_cast<uint8_t **>(self + 0x60);
    if (rec == nullptr) {
        return 0;
    }
    const uint32_t divisor = *reinterpret_cast<uint32_t *>(rec + 0x30);
    if (divisor == 0) {
        return 0;
    }
    const uint32_t v = ((uint32_t(CC_THISCALL *)(void *))VFUNC(this, 10))(this);
    const uint32_t q = (7u * v) / divisor;
    const uint32_t idx = (q <= 7u) ? 7u - q : 0u;
    return *reinterpret_cast<uint32_t *>(0x62C1F0u + 4u * idx);
}

CC_THISCALL uint32_t S4R_CCatapult_RatioTableEntry(game::simulation::CCatapult *self)
{
    const uint32_t result = self->RatioTableEntry();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* Entry 4 - q of the table at base (q <= 4), else entry 0: the common end of 0x4639F0. */
static uint32_t LevelTablePick(uint32_t base, uint32_t q)
{
    const uint32_t idx = (q <= 4u) ? 4u - q : 0u;
    return *reinterpret_cast<uint32_t *>(base + 4u * idx);
}

/* 0x4639F0 (thiscall, no arguments; ret 0): see CCatapult.hpp. */
uint32_t game::simulation::CCatapult::LevelTableEntry()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint8_t *rec = *reinterpret_cast<uint8_t **>(self + 0x60);
    if (rec == nullptr) {
        return 0;
    }
    const uint32_t flags = self[0x20];
    if ((flags & 0xFu) == 1u) {
        uint8_t *g = *reinterpret_cast<uint8_t **>(0x5D78ACu);
        int32_t n = *reinterpret_cast<int32_t *>(g + 8);
        if (n <= 0) {
            n = 1;
        }
        const uint32_t w = (flags & 0xFFu) >> 4;
        uint32_t r = ((uint32_t(CC_CDECL *)(uint32_t))0x4B72F0u)(w);
        const uint32_t cap = static_cast<uint32_t>(n) * 40u;
        if (cap == 0) {
            return *reinterpret_cast<uint32_t *>(0x62C1DCu);
        }
        if (r > cap) {
            r = cap;
        }
        return LevelTablePick(0x62C1DCu, (r * 4u) / cap);
    }
    const uint32_t b = self[0x6B];
    const uint32_t d = *reinterpret_cast<uint32_t *>(rec + 0x54);
    return LevelTablePick(0x62C1DCu, (b * 4u) / d);
}

CC_THISCALL uint32_t S4R_CCatapult_LevelTableEntry(game::simulation::CCatapult *self)
{
    const uint32_t result = self->LevelTableEntry();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* 0x463B00 (thiscall, no arguments; ret 0): virtual slot 5, see CCatapult.hpp. */
uint32_t game::simulation::CCatapult::StepAndDraw()
{
    ((void(CC_THISCALL *)(void *))0x46E5E0u)(this);
    const uint32_t flags = *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x14);
    if ((flags & 0x200u) != 0) {
        *reinterpret_cast<uint8_t *>(draw::kFrameByte) = static_cast<uint8_t>(RatioTableEntry());
        *reinterpret_cast<uint8_t *>(draw::kLevelByte) = static_cast<uint8_t>(LevelTableEntry());
    }
    return draw::kRecordBlock;
}

CC_THISCALL uint32_t S4R_CCatapult_StepAndDraw(game::simulation::CCatapult *self)
{
    const uint32_t result = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* 0x46E780 (thiscall, one argument not read; ret 4): see CCatapult.hpp. */
void game::simulation::CCatapult::AccumulateStep(uint32_t unusedA)
{
    (void)unusedA;
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint32_t value = ((uint32_t(CC_THISCALL *)(void *))VFUNC(this, 10))(this);
    const uint8_t *rec = *reinterpret_cast<uint8_t *const *>(self + 0x60);
    if (value < *reinterpret_cast<const uint32_t *>(rec + 0x30)) {
        const uint8_t step = *reinterpret_cast<const uint8_t *>(0x732BB0u);
        self[0x21] = static_cast<uint8_t>(self[0x21] + step);
    }
}

void CC_THISCALL S4R_CCatapult_AccumulateStep(game::simulation::CCatapult *self, uint32_t unusedA)
{
    self->AccumulateStep(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x463F60 (thiscall, no arguments; ret 0): see CCatapult.hpp. The call of 0x47BC10 is made by address: it is a mixin
   function with three stack arguments that it cleans up (ret 0xC). */
void game::simulation::CCatapult::Slot36()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint8_t *counter = *reinterpret_cast<uint8_t *const *>(0x00A32A04u);
    const uint32_t base = *reinterpret_cast<const uint32_t *>(0x005CB7F8u);
    const uint32_t edi = *reinterpret_cast<const uint32_t *>(counter + 0x20);
    if (*reinterpret_cast<const uint32_t *>(self + 0xD0) + base < edi) {
        LoadFromNeighbourPile();
        const uint32_t id = FindNearbyWord0C17();
        if (id != 0) {
            AccumulateStep(id);
        }
        *reinterpret_cast<uint32_t *>(self + 0xD0) = edi;
    }
    const bool reached = edi >= *reinterpret_cast<const uint32_t *>(self + 0x70);
    const uint8_t slotResult = ((uint8_t(CC_THISCALL *)(void *))VFUNC(this, 51))(this);
    uint32_t flags = (slotResult != 0 ? 0u : 2u) | (reached ? 0u : 1u);
    if ((*reinterpret_cast<const uint32_t *>(self + 0x14) & 0x8000u) == 0) {
        ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))0x0047BC10u)(self + 0xB0, this, edi, flags);
    }
}

void CC_THISCALL S4R_CCatapult_Slot36(game::simulation::CCatapult *self)
{
    self->Slot36();
    S4R_NO_TAIL_JUMP();
}

/* 0x463DF0 (thiscall, two stack arguments; ret 8): see CCatapult.hpp. */
void game::simulation::CCatapult::Slot33(uint32_t unusedA, uint32_t factor)
{
    (void)unusedA;
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint32_t constant = ((uint32_t(CC_THISCALL *)(void *))VFUNC(this, 57))(this);
    const uint8_t product = static_cast<uint8_t>(static_cast<uint8_t>(constant) * static_cast<uint8_t>(factor));
    *reinterpret_cast<uint32_t *>(self + 0xCC) = 0;
    self[0x6B] = static_cast<uint8_t>(self[0x6B] + product);
}

void CC_THISCALL S4R_CCatapult_Slot33(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t factor)
{
    self->Slot33(unusedA, factor);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

/* 0x463E20 (thiscall, one argument: the entity event; ret 4): virtual slot 27, see CCatapult.hpp. The original's SEH frame is not
   reproduced: its only unwind action (try state 0 around the slot-20 call) is 0x41A220, which stores the vtable 0x5C2524 into the
   local event again, so nothing is left to undo. The eax at the return is not reproduced: the member returns nothing. */
void game::simulation::CCatapult::ConvertEventIntoGoal(game::simulation::CEntityEvent *entityEvent)
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    if (entityEvent != nullptr && entityEvent->event == 0x11 && entityEvent->type == 0xD) {
        const uint32_t packed = static_cast<uint32_t>(entityEvent->data1);
        const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
        const int32_t y = static_cast<int32_t>(packed) >> 16;
        if (((uint8_t(CC_THISCALL *)(void *, int32_t, int32_t))0x004642F0u)(this, x, y) != 0) {
            return;
        }
        const int32_t index = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(self + 0xCC));
        if (index > 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[index];
            if (obj != nullptr && static_cast<uint8_t>(obj->kind) == 1) {
                if (obj->word0C == 0x3C) {
                    void *role = static_cast<game::simulation::CSettler *>(obj)->role;
                    ((void(CC_THISCALL *)(void *, uint32_t))0x00449050u)(role, packed);
                }
                if (obj->word0C == 1) {
                    /* the tile record of the cell at this object's position (+0x18 of this): the cell word table 0x681DFC */
                    const uint16_t *cells = *reinterpret_cast<const uint16_t *const *>(0x00681DFCu);
                    const int32_t width = *reinterpret_cast<const int32_t *>(0x006829A8u);
                    const uint32_t here = *reinterpret_cast<const uint32_t *>(self + 0x18);
                    const int32_t hereY = static_cast<int32_t>(here) >> 16;
                    const int32_t hereX = static_cast<int32_t>(here & 0xFFFFu);
                    const uint32_t cell = cells[hereY * width + hereX];
                    const int32_t value = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * cell) >> 16);
                    game::simulation::CEntityEvent local{};
                    local.vtbl = reinterpret_cast<void *>(0x005C2524u);
                    local.event = 9;
                    local.type = 0;
                    local.data0 = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(self + 0x08));
                    local.data1 = value;
                    local.data2 = 0;
                    ((void(CC_THISCALL *)(void *, game::simulation::CEntityEvent *))VFUNC(obj, 20))(obj, &local);
                    *reinterpret_cast<uint32_t *>(self + 0xCC) = 0;
                }
            }
        }
    }
    ((void(CC_THISCALL *)(void *, game::simulation::CEntityEvent *))0x0046E230u)(this, entityEvent);
}

CC_THISCALL void S4R_CCatapult_ConvertEventIntoGoal(game::simulation::CCatapult *self, game::simulation::CEntityEvent *entityEvent)
{
    self->ConvertEventIntoGoal(entityEvent);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x464460 (thiscall, one argument: the object id; ret 4): virtual slot 56, see CCatapult.hpp. The SEH frame of the original
   (handler 0x5B3E48, try state 0 around the slot-20 call) is not reproduced; its unwind map was not read. */
void game::simulation::CCatapult::Slot56(uint32_t objectId)
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    ((void(CC_THISCALL *)(void *, uint32_t))0x0046E100u)(this, objectId);   /* CCart::HandleObjectReached */
    const int32_t a8 = *reinterpret_cast<const int32_t *>(self + 0xA8);
    if (a8 <= 0) {
        return;
    }
    const int32_t index = *reinterpret_cast<const int32_t *>(self + 0xCC);
    if (index <= 0) {
        return;
    }
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[index];
    if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 1) {
        return;
    }
    /* the cell of the position at +0x18 (x low word, y high word) in the cell table 0x681DFC */
    const uint16_t *cells = *reinterpret_cast<const uint16_t *const *>(0x00681DFCu);
    const int32_t width = *reinterpret_cast<const int32_t *>(0x006829A8u);
    const uint32_t here = *reinterpret_cast<const uint32_t *>(self + 0x18);
    const int32_t hereY = static_cast<int32_t>(here) >> 16;
    const int32_t hereX = static_cast<int32_t>(here & 0xFFFFu);
    const uint32_t cell = cells[hereY * width + hereX];
    const int32_t value = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(0x009040FCu + 20u * cell) >> 16);
    game::simulation::CEntityEvent local{};
    local.vtbl = reinterpret_cast<void *>(0x005C2524u);
    local.event = 9;
    local.type = 0;
    local.data0 = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(self + 0x08));
    local.data1 = value;
    local.data2 = 0;
    ((void(CC_THISCALL *)(void *, game::simulation::CEntityEvent *))VFUNC(obj, 20))(obj, &local);
    *reinterpret_cast<uint32_t *>(self + 0xCC) = 0;
}

CC_THISCALL void S4R_CCatapult_Slot56(game::simulation::CCatapult *self, uint32_t objectId)
{
    self->Slot56(objectId);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x463830 (thiscall, ret 0): thunk to CCatapult::DtorBody */
void CC_THISCALL S4R_CCatapult_DtorBody(game::simulation::CCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::simulation::CCatapult *S4R_CCatapult_DeletingDestructor(game::simulation::CCatapult *self, uint32_t flags)
{
    game::simulation::CCatapult *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}
