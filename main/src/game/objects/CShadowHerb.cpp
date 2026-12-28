/*
 * game/objects/CShadowHerb.cpp - the class word (0x4121B0), the scalar deleting destructor (0x4121C0) and the destructor helper
 * (0x4121E0) of CShadowHerb (CShadowHerb.hpp).
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/GoalFinder.hpp"
#include "game/objects/CShadowHerb.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "resources/CGfxManager.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define SHADOWHERB_VTBL       ((void *)0x005C2BA8)            /* CShadowHerb */

/* 0x4121B0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CShadowHerb::ClassWord()
{
    return ClassWordValue();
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
    return this->type;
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
game::simulation::DrawRecord *game::simulation::CShadowHerb::StepAndDraw()
{
    CDecoObject &deco = *reinterpret_cast<CDecoObject *>(this);
    deco.AdvanceAnimation(deco.stage != 1 && deco.stage != 2);
    return deco.DrawImage(0x10, deco.animationFrame, 1);
}

namespace {

/* the goal finder (the global at 0x64F0C0, no RTTI class): its virtual slot 3 (+0x0C) with (x, y, 1). The callee cleans its
   three arguments (the original pushes them and does not pop). */
void CallFinderSlot3(int32_t x, int32_t y)
{
    void *finder = game::GoalFinder::Current();
    void **vtbl = *reinterpret_cast<void ***>(finder);
    ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t))(uintptr_t)vtbl[3])(finder, x, y, 1);
}

} /* namespace */

namespace {

/* the dword at +0x4C (the header has a word there; the original writes a dword) */
int32_t &Counter4C(void *obj)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x4C);
}

} /* namespace */

/* 0x412100 (thiscall, five stack arguments: x, y, word0C, id, unused; ret 0x14; returns this): see CShadowHerb.hpp. The base
   constructor gets the flag 0. The job of word0C goes to graphicsJob unchanged (no flag byte is added), stage is 0, and the frame
   count of the job becomes frameCount. The registration uses that count as its task. */
game::simulation::CShadowHerb *game::simulation::CShadowHerb::ConstructPlaced(int x, int y, int word0C, int id, int unused)
{
    (void)unused;
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->ConstructBase(x, y, word0C, id, 0);

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); }); /* unwind action 0x5B1B30 */
    vtbl = SHADOWHERB_VTBL;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, static_cast<int>(type));
    deco->graphicsJob = static_cast<uint16_t>(job);
    deco->playingForward = 1;
    deco->stage = 0;
    deco->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob));
    Counter4C(this) = 0;
    RegisterForLogicUpdate(deco->frameCount);
    onThrow.Dismiss();
    return this;
}

game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ConstructPlaced(game::simulation::CShadowHerb *self, int x, int y, int word0C, int id, int unused)
{
    game::simulation::CShadowHerb *result = self->ConstructPlaced(x, y, word0C, id, unused);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x14 of this function */
    return result;
}

/* 0x4124A0 (thiscall, no arguments; ret 0; virtual slot 25): see CShadowHerb.hpp. States 0 and 2 end with their own
   registration (1, and the frame count); state 1 registers with 1 or with 0x1F; state 3 returns after the removal. */
void game::simulation::CShadowHerb::LogicUpdate()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint8_t state = deco->stage;
    switch (state) {
    case 0: {
        deco->animationFrame = 0;
        const uint8_t next = static_cast<uint8_t>(state + 1);
        deco->stage = next;
        const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
        deco->graphicsJob = (uint16_t)(job + next);
        deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob);
        RegisterForLogicUpdate(1);
        return;
    }
    case 1:
        deco->animationFrame = static_cast<uint8_t>(deco->animationFrame + 1);
        if (deco->animationFrame < deco->frameCount) {
            RegisterForLogicUpdate(1);
            return;
        }
        deco->stage = static_cast<uint8_t>(state + 1);
        CallFinderSlot3(pos.X(), pos.Y());
        deco->animationFrame = static_cast<uint8_t>(deco->animationFrame - 1);
        RegisterForLogicUpdate(0x1F);
        return;
    case 2: {
        deco->animationFrame = 0;
        const uint8_t next = static_cast<uint8_t>(state + 1);
        deco->stage = next;
        const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
        deco->graphicsJob = (uint16_t)(job + next - 1);
        deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob);
        CallFinderSlot3(pos.X(), pos.Y());
        RegisterForLogicUpdate(deco->frameCount);
        return;
    }
    case 3:
        /* the object is removed: the deco manager's removal (0x40EA10, thiscall, the id) */
        CDecoObjects::Instance().RemoveObject((int)id);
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

CC_THISCALL game::simulation::DrawRecord *S4R_CShadowHerb_StepAndDraw(game::simulation::CShadowHerb *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x4122B0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CShadowHerb.hpp). The dword at +0x4C is
   read as a dword: the decorative lastTick and the two bytes after it. */
void game::simulation::CShadowHerb::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.OutBoolByte(deco->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(deco->stage); os << ' ';
    os << ' '; os << static_cast<int>(deco->frameCount); os << ' ';
    os << ' '; os << *reinterpret_cast<int32_t *>(&deco->lastTick); os << ' ';
}

void CC_THISCALL S4R_CShadowHerb_Dump(game::simulation::CShadowHerb *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4121F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CShadowHerb.hpp). The interface's
   load runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1) and the fields. */
game::simulation::CShadowHerb *game::simulation::CShadowHerb::ConstructForLoad(msvc6::IStream &stream)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceLoad(stream);

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); });
    vtbl = SHADOWHERB_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (bool *)(&deco->playingForward);
    short stage = 0;
    stream >> (&stage);
    deco->stage = static_cast<uint8_t>(stage);
    short frameCount = 0;
    stream >> (&frameCount);
    deco->frameCount = static_cast<uint8_t>(frameCount);
    int32_t lastTick = 0;
    stream >> (&lastTick);
    *reinterpret_cast<int32_t *>(&deco->lastTick) = lastTick; /* the original reads a dword here */
    onThrow.Dismiss();
    return this;
}

CC_THISCALL game::simulation::CShadowHerb *S4R_CShadowHerb_ConstructForLoad(game::simulation::CShadowHerb *self, void *stream)
{
    game::simulation::CShadowHerb *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
