/**
 * @file CWarShip.cpp
 * @brief CWarShip (RTTI, primary vtable 0x5CB250, derived from CVehicle)
 * @details
 *   Partial: the members of CWarShip.hpp (slots 0, 2, 5, 27, 36, 47, 55, 63 and the dtor body). The constructor is not rebuilt yet.
 */

#include "msvc6_stream.h"
#include "msvc6.h"
#include "s4.h"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/CWarShip.hpp"
#include "util/BlockPool.hpp"
#include "game/states/CStateGame.hpp"

using game::simulation::ObjectFlags;
using game::tasks::CEntityTask;

uint32_t game::simulation::CWarShip::ClassConstant()
{
    return 4;
}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self)
{
    return self->ClassConstant();
}

uint32_t game::simulation::CWarShip::GlobalWord62C50C()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C50Cu);
}

uint32_t CC_THISCALL S4R_CWarShip_GlobalWord62C50C(game::simulation::CWarShip *self)
{
    return self->GlobalWord62C50C();
}

void game::simulation::CWarShip::SaveKindRecord(msvc6::OStream &stream)
{
    Dump(stream);
    stream << ' ' << 1u << ' ';
}

/* 0x46D060 (thiscall, one argument: the stream; ret 4; virtual slot 1 of the warship kinds' writers): the debug dump. CShip::Write
   (0x4675A0) runs on this, then ' ' 1 ' ', then ' ' bool ' ' (the byte at +0xC0), ' ' int ' ' (the dword at +0xB4) and ' ' unsigned
   ' ' (the dword at +0xB8). */
void game::simulation::CWarShip::Dump(msvc6::OStream &os)
{
    reinterpret_cast<game::simulation::CShip *>(this)->Write(os);
    os << ' ' << 1u << ' ' << ' ';
    const uint8_t *base = reinterpret_cast<const uint8_t *>(this);
    const uint8_t byteC0 = base[0xC0];
    const int32_t dwordB4 = *reinterpret_cast<const int32_t *>(base + 0xB4);
    const uint32_t dwordB8 = *reinterpret_cast<const uint32_t *>(base + 0xB8);
    os.OutBoolByte(byteC0) << ' ' << ' ' << dwordB4 << ' ' << ' ' << dwordB8 << ' ';
}

/* 0x46D290 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
uint32_t game::simulation::CWarShip::StepAndDraw()
{
    ((void(CC_THISCALL *)(void *))0x00467600u)(this);
    if (this->HasFlag(ObjectFlags::Selected)) {
        const uint8_t ratio = ((uint8_t(CC_THISCALL *)(void *))0x00467D30u)(this);
        *reinterpret_cast<uint8_t *>(draw::kFrameByte) = ratio;
        const uint8_t level = ((uint8_t(CC_THISCALL *)(void *))0x0046D1F0u)(this);
        *reinterpret_cast<uint8_t *>(draw::kLevelByte) = level;
    }
    return draw::kRecordBlock;
}

uint32_t CC_THISCALL S4R_CWarShip_StepAndDraw(game::simulation::CWarShip *self)
{
    const uint32_t result = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46D1B0 (thiscall, one stack argument; ret 4): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot27(const uint8_t *object)
{
    if (object == nullptr || *reinterpret_cast<const uint32_t *>(object + 4) != 0x11u
        || *reinterpret_cast<const uint32_t *>(object + 8) != 0xDu) {
        ((void(CC_THISCALL *)(void *, const uint8_t *))0x0046A8F0u)(this, object);
        return;
    }
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + 0x10);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint8_t found = ((uint8_t(CC_THISCALL *)(void *, uint32_t, int32_t))0x0046D570u)(this, x, y);
    if (found == 0) {
        ((void(CC_THISCALL *)(void *, const uint8_t *))0x0046A8F0u)(this, object);
    }
}

void CC_THISCALL S4R_CWarShip_Slot27(game::simulation::CWarShip *self, const uint8_t *object)
{
    self->Slot27(object);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x46D2C0 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot36()
{
    uint8_t *counter = reinterpret_cast<uint8_t *>(game::states::game::CStateGame::Current());
    const uint32_t clock = *reinterpret_cast<const uint32_t *>(counter + 0x20);
    const bool reached = clock >= dword70;
    const uint8_t slotResult = ((uint8_t(CC_THISCALL *)(void *))VFUNC(this, 51))(this);
    const uint32_t flags = (slotResult != 0 ? 0u : 2u) | (reached ? 0u : 1u);
    const uint32_t threshold = timerA4
        + *reinterpret_cast<const uint32_t *>(0x005CA4DCu);
    if (threshold < clock) {
        ((void(CC_THISCALL *)(void *))0x0046D630u)(this);
        const uint32_t object = ((uint32_t(CC_THISCALL *)(void *))0x00467C70u)(this);
        if (object != 0) {
            ((void(CC_THISCALL *)(void *, uint32_t))0x00467D00u)(this, object);
        }
        timerA4 = clock;
    }
    ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))0x0047BC10u)(&mixin, this, clock, flags);
}

void CC_THISCALL S4R_CWarShip_Slot36(game::simulation::CWarShip *self)
{
    self->Slot36();
    S4R_NO_TAIL_JUMP();
}

/* 0x46D340 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot47()
{
    ApplyRecord(nullptr);
    CWarShipMixin *const mixinPtr = &mixin;
    const uint8_t count = taskCursor;
    CEntityTask *entry = nullptr;
    if (count != 0) {
        entry = tasks.first + count - 1;
    }
    if (entry == nullptr) {
        ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixinPtr, 0))(mixinPtr, this, 0xFFFFFFFFu, 0u);
    } else {
        const uint8_t kind = entry->type;
        switch (kind) {
        case 6: {
            /* 0x46D3B8: the position of the words +0xA and +0xC, flag 0x200000 */
            const int16_t wa = static_cast<int16_t>(entry->x);
            const int16_t wc = static_cast<int16_t>(entry->y);
            const uint32_t pos = static_cast<uint32_t>((static_cast<int32_t>(wc) << 16) + static_cast<int32_t>(wa));
            ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixinPtr, 0))(mixinPtr, this, pos, 0x200000u);
            break;
        }
        case 7:
        case 8: {
            /* 0x46D40F (7) and 0x46D3E7 (8, the words are first taken from the dword +0x18 of this when one is negative) */
            int16_t *wa = reinterpret_cast<int16_t *>(&entry->x);
            int16_t *wc = reinterpret_cast<int16_t *>(&entry->y);
            if (kind == 8 && (*wc < 0 || *wa < 0)) {
                const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
                *wa = static_cast<int16_t>(packed & 0xFFFFu);
                *wc = static_cast<int16_t>(static_cast<int32_t>(packed) >> 16);
            }
            const uint32_t pos = static_cast<uint32_t>((static_cast<int32_t>(*wc) << 16) + static_cast<int32_t>(*wa));
            ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixinPtr, 0))(mixinPtr, this, pos, 0x100000u);
            break;
        }
        case 10: {
            /* 0x46D390: the zero-extended word +0x10, flag 0x600000 */
            const uint32_t pos = entry->word10;
            ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixinPtr, 0))(mixinPtr, this, pos, 0x600000u);
            break;
        }
        case 36: {
            /* 0x46D43E: clears the flag 0x100 of +0x14, then 0x46C350 on the table at 0x731EF8 with the word +8; no slot 36 */
            this->RemoveFlag(ObjectFlags::Visible);
            const uint32_t ownId = id;
            ((void(CC_THISCALL *)(void *, uint32_t))0x0046C350u)(reinterpret_cast<void *>(0x00731EF8u), ownId);
            return;
        }
        default:
            ((void(CC_THISCALL *)(void *, void *, uint32_t, uint32_t))VFUNC(mixinPtr, 0))(mixinPtr, this, 0xFFFFFFFFu, 0u);
            break;
        }
    }
    ((void(CC_THISCALL *)(void *))VFUNC(this, 36))(this);
}

void CC_THISCALL S4R_CWarShip_Slot47(game::simulation::CWarShip *self)
{
    self->Slot47();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x46CF60 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
void game::simulation::CWarShip::DtorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005CB250);
    mixin.vtbl = reinterpret_cast<void *>(0x005CB238);
    ((void(CC_THISCALL *)(void *))0x00467500u)(this);
}

void CC_THISCALL S4R_CWarShip_DtorBody(game::simulation::CWarShip *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x46CF40 (thiscall, one argument: the flags; ret 4): see CWarShip.hpp. */
game::simulation::CWarShip *game::simulation::CWarShip::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if ((flags & 1u) != 0) {
        ((void(CC_CDECL *)(void *))0x0046D170u)(this);
    }
    return this;
}

game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_DeletingDestructor(game::simulation::CWarShip *self, uint32_t flags)
{
    game::simulation::CWarShip *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x46D170 (cdecl, one argument: the block; ret 0): the pool free on the table at 0x731EF8, the same code as
   util::BlockPool::FreeBlock (see CWarShip.hpp) */
void game::simulation::CWarShip::FreeBlock(void *block)
{
    reinterpret_cast<util::BlockPool *>(0x00731EF8)->FreeBlock(block);
}

void CC_CDECL S4R_CWarShip_FreeBlock_46D170(void *block)
{
    game::simulation::CWarShip::FreeBlock(block);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

void CC_THISCALL S4R_CWarShip_Dump(game::simulation::CWarShip *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
