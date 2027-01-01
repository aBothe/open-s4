/*
 * game/objects/CMushroom.cpp - the class word (0x4114A0), the scalar deleting destructor (0x4114B0) and the destructor helper (0x411560)
 * of CMushroom (CMushroom.hpp).
 */
#include "msvc6.h"
#include "game/persistence/EntityLoad.hpp"
#include "util/CRandom.hpp"
#include "game/states/CStateGame.hpp"
#include "game/objects/CMushroom.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

int CMushroom::SaveClassId() { return ClassWord(); }
void CMushroom::WriteSaveRecord(io::stream::TextWriter &stream) { Dump(stream); }
DrawRecord *CMushroom::UpdateImage() { return StepAndDraw(); }
unsigned CMushroom::ApplyHealing(int amount) { return static_cast<unsigned>(ReturnOne(amount)); }
void CMushroom::ApplyDamage(int amount) { AdvanceFrames(amount); }
void CMushroom::TickLogic() { LogicUpdate(); }
void CMushroom::operator delete(void *block) { CDecoObjects::FreeBlock(block); }


/* 0x4114A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CMushroom::ClassWord()
{
    return ClassWordValue();
}

}

int CC_THISCALL S4R_CMushroom_ClassWord(game::simulation::CMushroom *self) { return self->ClassWord(); }
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ScalarDeleting(game::simulation::CMushroom *self, unsigned flags)
{
    self->CMushroom::~CMushroom();
    if ((flags & 1) != 0)
        game::simulation::CMushroom::operator delete(self);
    return self;
}
void CC_THISCALL S4R_CMushroom_Destruct(game::simulation::CMushroom *self) { self->CMushroom::~CMushroom(); S4R_NO_TAIL_JUMP(); }

/* 0x4114D0 (thiscall, record, id, x, y; ret 0x10; returns this): the constructor, as listed. The original's exception frame (fs:[0])
   only restores the chain on the way out; it is not reproduced. */
game::simulation::CMushroom::CMushroom(const uint8_t *record, int id, int x, int y)
    : SequencedDecoObject(record, id, x, y)
{
    growthCounter = 0;
    this->stage = 3;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, static_cast<int>(this->type));
    this->graphicsJob = static_cast<uint16_t>(job + this->stage);
    const CDecoObject *const source = reinterpret_cast<const CDecoObject *>(record);
    this->frameCount = source->frameCount;
    this->animationFrame = source->animationFrame;
    this->playingForward = 1;
}

game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_Construct(game::simulation::CMushroom *self, const uint8_t *record, int id, int x, int y)
{
    return ::new (static_cast<void *>(self)) game::simulation::CMushroom(record, id, x, y);
}

/* 0x4113B0 (thiscall, five arguments: x, y, word0C, id, flag; ret 0x14; returns this): see CMushroom.hpp. The flag byte at +0x49 is the raw
   argument; the base constructor gets 0 or 1 (setne). The frame count divides the random value: a zero count faults in the original too. */
game::simulation::CMushroom::CMushroom(int x, int y, int word0C, int id, int flag)
    : SequencedDecoObject(x, y, word0C, id, static_cast<uint8_t>(flag != 0 ? 1 : 0))
{
    this->playingForward = 1;
    this->stage = static_cast<uint8_t>(flag);
    growthCounter = 0;

    const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), static_cast<int>(type));
    this->graphicsJob = static_cast<uint16_t>(job + this->stage);
    this->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob));
    if (this->stage == 0) {
        RegisterForLogicUpdate(0x1F);
        this->animationFrame = 0;
    } else {
        util::CRandom *rng = &game::states::game::CStateGame::Current()->gameType.random;
        const uint32_t seed = rng->Step();
        this->animationFrame = static_cast<uint8_t>((seed >> 16) % this->frameCount);
        AddFlag(ObjectFlags::Bit25);
    }
}

CC_THISCALL game::simulation::CMushroom *S4R_CMushroom_ConstructPlaced(game::simulation::CMushroom *self, int x, int y, int word0C, int id, int flag)
{
    game::simulation::CMushroom *result = ::new (static_cast<void *>(self)) game::simulation::CMushroom(x, y, word0C, id, flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x14 of this function */
    return result;
}

/* 0x411570 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, the mirror of CPlant::ConstructForLoad
   (CPlant.cpp). The interface's load runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1;
   else ThrowInvalidEntityVersion), the bool at +0x48, the shorts at +0x49 and +0x4A and the dword at +0x4C. */
game::simulation::CMushroom::CMushroom(io::stream::TextReader &stream)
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

game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ConstructForLoad(game::simulation::CMushroom *self, void *stream)
{
    game::simulation::CMushroom *result = ::new (static_cast<void *>(self)) game::simulation::CMushroom(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x411960 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CMushroom::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CMushroom_ReturnOne(game::simulation::CMushroom *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x411900 (thiscall, one argument, unused; ret 4; virtual slot 8): one step of the mushroom's sequence, the same instructions
   as CPlant::AdvanceFrames (0x411FF0) with step 1. The gfx manager is the global at 0x00A32A1C, read before each call as the
   original does. The name is a guess. */
void game::simulation::CMushroom::AdvanceFrames(int32_t unused)
{
    (void)unused;
    this->stage = (uint8_t)(this->stage + 1);
    this->RemoveFlag(ObjectFlags::Bit25);
    this->animationFrame = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, (int)this->type);
    const uint16_t frame = (uint16_t)(job + this->stage);
    this->graphicsJob = frame;
    gfx = resources::CGfxManager::Current();
    this->frameCount = (uint8_t)S4R_GfxObjectFrames(gfx, (unsigned)frame);
    /* the original stores a dword zero at +0x4C (lastTick and the two bytes after it) */
    growthCounter = 0;
    RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CMushroom_AdvanceFrames(game::simulation::CMushroom *self, int32_t unused)
{
    self->AdvanceFrames(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x411790 (thiscall, no arguments; ret 0; virtual slot 5): the same instructions as CHive::StepAndDraw (0x410F40), see CHive.cpp */
game::simulation::DrawRecord *game::simulation::CMushroom::StepAndDraw()
{
    this->AdvanceAnimation(true);
    return this->DrawImage(0x10, this->animationFrame, 1);
}

/* 0x411810 (thiscall, no arguments; ret 0; virtual slot 25): see CMushroom.hpp. Only the state-3 path returns before the
   registration with 0x1F (after the cell marks); the removal path returns too. */
void game::simulation::CMushroom::LogicUpdate()
{
    const uint8_t state = this->stage;
    switch (state) {
    case 0:
    case 1:
    case 2:
        if (AddToCounter(growthCounter, 1u) >= 5) {
            growthCounter = 0;
            const uint8_t next = static_cast<uint8_t>(state + 1);
            this->stage = next;
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            this->graphicsJob = (uint16_t)(job + next);
            if (next == 3) {
                CDecoObjects::Instance().SetCellMarks(pos.X(), pos.Y(), (int)type, 0);
                return;
            }
        }
        break;
    case 3:
        growthCounter = 0;
        break;
    case 4:
        if (AddToCounter(growthCounter, 1u) >= 5) {
            this->animationFrame = static_cast<uint8_t>(this->animationFrame + 1);
            growthCounter = 0;
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob);
            if (static_cast<uint32_t>(this->animationFrame) >= frames) {
                /* the object is removed: the deco manager's removal (0x40EA10, thiscall, the id) */
                CDecoObjects::Instance().RemoveObject((int)id);
                return;
            }
        }
        break;
    default:
        return;
    }
    RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CMushroom_LogicUpdate(game::simulation::CMushroom *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::simulation::DrawRecord *S4R_CMushroom_StepAndDraw(game::simulation::CMushroom *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x411630 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CMushroom.hpp). The dword at +0x4C is
   read as a dword: the decorative lastTick and the two bytes after it. */
void game::simulation::CMushroom::Dump(io::stream::TextWriter &os)
{
    this->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.PutBoolByte(this->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(this->stage); os << ' ';
    os << ' '; os << static_cast<int>(this->frameCount); os << ' ';
    os << ' '; os << growthCounter; os << ' ';
}

void CC_THISCALL S4R_CMushroom_Dump(game::simulation::CMushroom *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}
