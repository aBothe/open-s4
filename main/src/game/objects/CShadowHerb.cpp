/*
 * game/objects/CShadowHerb.cpp - the class word (0x4121B0), the scalar deleting destructor (0x4121C0) and the destructor helper
 * (0x4121E0) of CShadowHerb (CShadowHerb.hpp).
 */
#include "game/CDarkTribe.hpp"
#include "msvc6.h"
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

int CShadowHerb::SaveClassId() { return ClassWord(); }
void CShadowHerb::WriteSaveRecord(io::stream::TextWriter &stream) { Dump(stream); }
DrawRecord *CShadowHerb::UpdateImage() { return StepAndDraw(); }
unsigned CShadowHerb::ApplyHealing(int amount) { return static_cast<unsigned>(ReturnOne(amount)); }
void CShadowHerb::ApplyDamage(int amount) { NoOpSlot8(amount); }
int32_t CShadowHerb::EntitySlot28(int32_t value) { return ReturnWord0C(value); }
void CShadowHerb::TickLogic() { LogicUpdate(); }
void CShadowHerb::operator delete(void *block) { CDecoObjects::FreeBlock(block); }


/* 0x4121B0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CShadowHerb::ClassWord()
{
    return ClassWordValue();
}

}

int CC_THISCALL S4R_CShadowHerb_ClassWord(game::simulation::CShadowHerb *self) { return self->ClassWord(); }
game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ScalarDeleting(game::simulation::CShadowHerb *self, unsigned flags)
{
    self->CShadowHerb::~CShadowHerb();
    if ((flags & 1) != 0)
        game::simulation::CShadowHerb::operator delete(self);
    return self;
}
void CC_THISCALL S4R_CShadowHerb_Destruct(game::simulation::CShadowHerb *self) { self->CShadowHerb::~CShadowHerb(); S4R_NO_TAIL_JUMP(); }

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
    this->AdvanceAnimation(this->stage != 1 && this->stage != 2);
    return this->DrawImage(0x10, this->animationFrame, 1);
}

namespace {

/* the goal finder (the global at 0x64F0C0, the CDarkTribe object): its slot 3 (+0x0C) with (x, y, 1). The callee cleans its
   three arguments (the original pushes them and does not pop). */
void CallFinderSlot3(int32_t x, int32_t y)
{
    game::GoalFinder::Current()->CallSlot3(x, y, 1);
}

} /* namespace */

/* 0x412100 (thiscall, five stack arguments: x, y, word0C, id, unused; ret 0x14; returns this): see CShadowHerb.hpp. The base
   constructor gets the flag 0. The job of word0C goes to graphicsJob unchanged (no flag byte is added), stage is 0, and the frame
   count of the job becomes frameCount. The registration uses that count as its task. */
game::simulation::CShadowHerb::CShadowHerb(int x, int y, int word0C, int id, int unused)
    : SequencedDecoObject(x, y, word0C, id, static_cast<uint8_t>(0))
{
    (void)unused;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, static_cast<int>(type));
    this->graphicsJob = static_cast<uint16_t>(job);
    this->playingForward = 1;
    this->stage = 0;
    this->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob));
    growthCounter = 0;
    RegisterForLogicUpdate(this->frameCount);
}

game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ConstructPlaced(game::simulation::CShadowHerb *self, int x, int y, int word0C, int id, int unused)
{
    game::simulation::CShadowHerb *result = ::new (static_cast<void *>(self)) game::simulation::CShadowHerb(x, y, word0C, id, unused);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x14 of this function */
    return result;
}

/* 0x4124A0 (thiscall, no arguments; ret 0; virtual slot 25): see CShadowHerb.hpp. States 0 and 2 end with their own
   registration (1, and the frame count); state 1 registers with 1 or with 0x1F; state 3 returns after the removal. */
void game::simulation::CShadowHerb::LogicUpdate()
{
    const uint8_t state = this->stage;
    switch (state) {
    case 0: {
        this->animationFrame = 0;
        const uint8_t next = static_cast<uint8_t>(state + 1);
        this->stage = next;
        const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
        this->graphicsJob = (uint16_t)(job + next);
        this->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob);
        RegisterForLogicUpdate(1);
        return;
    }
    case 1:
        this->animationFrame = static_cast<uint8_t>(this->animationFrame + 1);
        if (this->animationFrame < this->frameCount) {
            RegisterForLogicUpdate(1);
            return;
        }
        this->stage = static_cast<uint8_t>(state + 1);
        CallFinderSlot3(pos.X(), pos.Y());
        this->animationFrame = static_cast<uint8_t>(this->animationFrame - 1);
        RegisterForLogicUpdate(0x1F);
        return;
    case 2: {
        this->animationFrame = 0;
        const uint8_t next = static_cast<uint8_t>(state + 1);
        this->stage = next;
        const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
        this->graphicsJob = (uint16_t)(job + next - 1);
        this->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob);
        CallFinderSlot3(pos.X(), pos.Y());
        RegisterForLogicUpdate(this->frameCount);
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
void game::simulation::CShadowHerb::Dump(io::stream::TextWriter &os)
{
    this->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.PutBoolByte(this->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(this->stage); os << ' ';
    os << ' '; os << static_cast<int>(this->frameCount); os << ' ';
    os << ' '; os << growthCounter; os << ' ';
}

void CC_THISCALL S4R_CShadowHerb_Dump(game::simulation::CShadowHerb *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4121F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CShadowHerb.hpp). The interface's
   load runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1) and the fields. */
game::simulation::CShadowHerb::CShadowHerb(io::stream::TextReader &stream)
    : SequencedDecoObject(stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (bool *)(&this->playingForward);
    short stage = 0;
    stream >> (&stage);
    this->stage = static_cast<uint8_t>(stage);
    short frameCount = 0;
    stream >> (&frameCount);
    this->frameCount = static_cast<uint8_t>(frameCount);
    int32_t lastTick = 0;
    stream >> (&lastTick);
    growthCounter = lastTick; /* the original reads a dword here */
}

CC_THISCALL game::simulation::CShadowHerb *S4R_CShadowHerb_ConstructForLoad(game::simulation::CShadowHerb *self, void *stream)
{
    game::simulation::CShadowHerb *result = ::new (static_cast<void *>(self)) game::simulation::CShadowHerb(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
