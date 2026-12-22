/*
 * game/objects/CShadowHerb.cpp - the class word (0x4121B0), the scalar deleting destructor (0x4121C0) and the destructor helper
 * (0x4121E0) of CShadowHerb (CShadowHerb.hpp).
 */
#include "s4.h"
#include "game/objects/CShadowHerb.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/CGameClock.hpp"
#include "resources/CGfxManager.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define SHADOWHERB_VTBL       ((void *)0x005C2BA8)            /* CShadowHerb */
#define SHADOWHERB_CLASS_WORD  GAME_VAR(int, 0x00626CA0)       /* the dword returned by slot 0 */

/* 0x4121B0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CShadowHerb::ClassWord()
{
    return SHADOWHERB_CLASS_WORD;
}

/* 0x4121E0 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CShadowHerb::Destruct()
{
    vtbl = SHADOWHERB_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x4121C0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CShadowHerb *CShadowHerb::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CShadowHerb_ClassWord(game::simulation::CShadowHerb *self) { return self->ClassWord(); }
game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ScalarDeleting(game::simulation::CShadowHerb *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CShadowHerb_Destruct(game::simulation::CShadowHerb *self) { self->Destruct(); }

/* 0x4125F0 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CShadowHerb::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CShadowHerb_ReturnOne(game::simulation::CShadowHerb *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x412600 (thiscall, one argument, unused; ret 4; virtual slot 28): the word at +0x0C, zero-extended */
uint16_t game::simulation::CShadowHerb::ReturnWord0C(int32_t unused)
{
    (void)unused;
    return *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(this) + 0x0C);
}

int32_t CC_THISCALL S4R_CShadowHerb_ReturnWord0C(game::simulation::CShadowHerb *self, int32_t unused)
{
    const int32_t result = self->ReturnWord0C(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CShadowHerb::NoOpSlot8(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_CShadowHerb_NoOpSlot8(game::simulation::CShadowHerb *self, int32_t unused)
{
    self->NoOpSlot8(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x412410 (thiscall, no arguments; ret 0; virtual slot 5): the time dword at +0x2C takes the game tick; a nonzero difference
   moves the counter at +0x24 modulo the period at +0x4A, but not while the flag byte at +0x49 is 1 or 2. Then the draw record
   0x732C98 is filled (kind 0x10, the draw flag) and returned in eax. */
void *game::simulation::CShadowHerb::Tick()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t delta = now - deco->dword2C;
    deco->dword2C = now;
    if (delta != 0 && deco->flag49 != 1 && deco->flag49 != 2)
        deco->byte24 = (uint8_t)(((uint32_t)deco->byte24 + delta) % deco->byte4A);
    S4R_GfxGetObjectImage(resources::CGfxManager::Current(),
                          reinterpret_cast<resources::GfxImage *>(uintptr_t(draw::kRecordBlock)), deco->word26, deco->byte24, 1);
    GAME_VAR(uint8_t, draw::kKind) = 0x10;
    GAME_VAR(uint8_t, draw::kStateKind) = 0;
    GAME_VAR(uint8_t, draw::kFlag) = ((flags & (ObjectFlags::Visible | ObjectFlags::Hidden)) == ObjectFlags::Visible) ? 1 : 0;
    return reinterpret_cast<void *>(uintptr_t(draw::kRecordBlock));
}

namespace {

/* the goal finder (the global at 0x64F0C0, no RTTI class): its virtual slot 3 (+0x0C) with (x, y, 1). The callee cleans its
   three arguments (the original pushes them and does not pop). */
void CallFinderSlot3(int32_t x, int32_t y)
{
    void *finder = GAME_VAR(void *, 0x0064F0C0);
    void **vtbl = *reinterpret_cast<void ***>(finder);
    ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t))(uintptr_t)vtbl[3])(finder, x, y, 1);
}

} /* namespace */

/* 0x4124A0 (thiscall, no arguments; ret 0; virtual slot 25): see CShadowHerb.hpp. States 0 and 2 end with their own
   registration (1, and the frame count); state 1 registers with 1 or with 0x1F; state 3 returns after the removal. */
void game::simulation::CShadowHerb::LogicUpdate()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint8_t state = deco->flag49;
    switch (state) {
    case 0: {
        deco->byte24 = 0;
        const uint8_t next = static_cast<uint8_t>(state + 1);
        deco->flag49 = next;
        const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
        deco->word26 = (uint16_t)(job + next);
        deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->word26);
        RegisterForLogicUpdate(1);
        return;
    }
    case 1:
        deco->byte24 = static_cast<uint8_t>(deco->byte24 + 1);
        if (deco->byte24 < deco->byte4A) {
            RegisterForLogicUpdate(1);
            return;
        }
        deco->flag49 = static_cast<uint8_t>(state + 1);
        CallFinderSlot3(pos.X(), pos.Y());
        deco->byte24 = static_cast<uint8_t>(deco->byte24 - 1);
        RegisterForLogicUpdate(0x1F);
        return;
    case 2: {
        deco->byte24 = 0;
        const uint8_t next = static_cast<uint8_t>(state + 1);
        deco->flag49 = next;
        const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
        deco->word26 = (uint16_t)(job + next - 1);
        deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->word26);
        CallFinderSlot3(pos.X(), pos.Y());
        RegisterForLogicUpdate(deco->byte4A);
        return;
    }
    case 3:
        /* the object is removed: the deco manager's removal (0x40EA10, thiscall, the id) */
        ((void (CC_THISCALL *)(void *, int))0x0040EA10)(&CDecoObjects::Instance(), (int)id);
        return;
    default:
        return;
    }
}

void CC_THISCALL S4R_CShadowHerb_LogicUpdate(game::simulation::CShadowHerb *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CShadowHerb_Tick(game::simulation::CShadowHerb *self)
{
    void *result = self->Tick();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4122B0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CShadowHerb.hpp). The dword at +0x4C is
   read as a dword: the decorative word4C and the two bytes after it. */
void game::simulation::CShadowHerb::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os.OutSpace(); os << 1u; os.OutSpace();
    os.OutSpace(); os.OutBoolByte(deco->flag48); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(deco->flag49); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(deco->byte4A); os.OutSpace();
    os.OutSpace(); os << *reinterpret_cast<int32_t *>(&deco->word4C); os.OutSpace();
}

void CC_THISCALL S4R_CShadowHerb_Dump(game::simulation::CShadowHerb *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
