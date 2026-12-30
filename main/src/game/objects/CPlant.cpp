/**
 * @file CPlant.cpp
 * @brief CPlant (vtable 0x5C2A5C), CMushroom (0x5C2910), CShadowHerb (0x5C2BA8), CStone (0x5C2CF4), CHive (0x5C27C4) (namespace game::simulation)
 * @details
 *   `src/game/objects/CPlant.cpp`, `CMushroom.cpp`, `CShadowHerb.cpp`, `CStone.cpp`, `CHive.cpp`
 *   the same shape as CTree, partly rebuilt: each class word (0x411AF0, 0x4114A0, 0x4121B0, 0x412730, 0x410C50), the scalar deleting destructor (0x411B00, 0x4114B0, 0x4121C0, 0x412740, 0x410C60) and the destructor helper (0x411BC0, 0x411560, 0x4121E0, 0x4127E0, 0x410CE0). The stone's helper clears the terrain byte of its cell when the stone cannot be built over, then runs the shared destructor 0x40D800; its EH frame (handler 0x5B1BB8) is not reproduced: nothing in the body throws. The pool free is CDecoObjects::FreeBlock (0x40DD40): the copies at 0x411DE0, 0x411750, 0x4123D0, 0x412960 and 0x410F00 are the same instructions. Checked: 2012 of 2012 installed, `checkrets` 0 mismatches, romans1 seed trace identical with the 15 hooks skipped (7 of 7 lines). Not verified in game: no run destroyed one of these objects, so the hooks were not exercised. The saves (slot 1), the loads and the other slots stay original.
 */

/*
 * game/objects/CPlant.cpp - the class word (0x411AF0), the scalar deleting destructor (0x411B00) and the destructor helper (0x411BC0)
 * of CPlant (CPlant.hpp).
 */
#include "config/ConfigVariables.hpp"
#include "s4.h"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CPlant.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "util/CRandom.hpp"
#include "game/states/CStateGame.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

int CPlant::SaveClassId() { return ClassWord(); }
void CPlant::WriteSaveRecord(io::stream::TextWriter &stream) { Dump(stream); }
DrawRecord *CPlant::UpdateImage() { return StepAndDraw(); }
unsigned CPlant::ApplyHealing(int amount) { return static_cast<unsigned>(ReturnOne(amount)); }
void CPlant::ApplyDamage(int amount) { NoOpSlot8(amount); }
void CPlant::EntitySlot9(int value) { AdvanceFrames(static_cast<uint8_t>(value)); }
unsigned CPlant::EntitySlot15() { return ReturnByte4B(); }
void CPlant::TickLogic() { LogicUpdate(); }
void CPlant::operator delete(void *block) { CDecoObjects::FreeBlock(block); }


/* 0x411AF0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CPlant::ClassWord()
{
    return SlotZeroWord();
}

/* 0x411B20 (thiscall, four arguments: the source object, the new id, x, y; ret 0x10): the constructor of a grown plant.
   The source is the interface constructor's record (0x40D770). The order of the stores is the original's: the flags, the
   vtable, stage, the graphicsJob (the job of word0C plus stage, from 0x586030), the bytes copied from the source, playingForward. The
   frame has one unwind action: after the interface constructor it destructs that base. */
CPlant::CPlant(const CDecoObject *source, int id, int x, int y)
    : SequencedDecoObject(reinterpret_cast<const uint8_t *>(source), id, x, y)
{
    growthCounter = 0;
    AddFlag(ObjectFlags::Bit25);
    this->stage = 3;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, this->type);
    this->graphicsJob = (uint16_t)(job + this->stage);
    this->frameCount = source->frameCount;
    this->animationFrame = source->animationFrame;
    this->playingForward = 1;
    this->byte4B = source->byte4B;
}

/* 0x411FF0 (thiscall, one argument: the step, a byte; ret 4; void): virtual slot 9. See CPlant.hpp. The gfx manager is the
   global at 0x00A32A1C, read before each call as the original does. */
void CPlant::AdvanceFrames(uint8_t step)
{
    this->stage = (uint8_t)(this->stage + step);
    this->RemoveFlag(ObjectFlags::Bit25);
    this->animationFrame = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, this->type);
    const uint16_t frame = (uint16_t)(job + this->stage);
    this->graphicsJob = frame;
    gfx = resources::CGfxManager::Current();
    this->frameCount = (uint8_t)S4R_GfxObjectFrames(gfx, frame);
    growthCounter = 0;
    RegisterForLogicUpdate(0x1F);
}

}

int CC_THISCALL S4R_CPlant_ClassWord(game::simulation::CPlant *self) { return self->ClassWord(); }
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ScalarDeleting(game::simulation::CPlant *self, unsigned flags)
{
    self->CPlant::~CPlant();
    if ((flags & 1) != 0)
        game::simulation::CPlant::operator delete(self);
    return self;
}
void CC_THISCALL S4R_CPlant_Destruct(game::simulation::CPlant *self) { self->CPlant::~CPlant(); S4R_NO_TAIL_JUMP(); }
game::simulation::CPlant *CC_THISCALL S4R_CPlant_Construct(game::simulation::CPlant *self, const game::simulation::CDecoObject *source, int id, int x, int y)
{
    return ::new (static_cast<void *>(self)) game::simulation::CPlant(source, id, x, y);
}

void CC_THISCALL S4R_CPlant_AdvanceFrames(game::simulation::CPlant *self, uint8_t step)
{
    self->AdvanceFrames(step);
    S4R_NO_TAIL_JUMP();
}

/* 0x412070 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CPlant::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CPlant_ReturnOne(game::simulation::CPlant *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x411AE0 (thiscall, no arguments; ret 0; virtual slot 15): the byte at +0x4B of the decorative object */
uint8_t game::simulation::CPlant::ReturnByte4B()
{
    return byte4B;
}

int32_t CC_THISCALL S4R_CPlant_ReturnByte4B(game::simulation::CPlant *self)
{
    const int32_t result = self->ReturnByte4B();
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CPlant::NoOpSlot8(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_CPlant_NoOpSlot8(game::simulation::CPlant *self, int32_t unused)
{
    self->NoOpSlot8(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x411E20 (thiscall, no arguments; ret 0; virtual slot 5): the time dword at +0x2C takes the game tick; a nonzero difference
   moves the counter at +0x24 modulo the period at +0x4A, but only while the flag byte at +0x49 is below 4. Then the draw record
   0x732C98 is filled (kind 0x10, the draw flag) and returned in eax. */
game::simulation::DrawRecord *game::simulation::CPlant::StepAndDraw()
{
    this->AdvanceAnimation(this->stage < 4);
    return this->DrawImage(0x10, this->animationFrame, 1);
}

namespace {

/* the game's random generator: the CRandom at +0x4C of the CStateGame object at 0xA32A04 (the same as CMushroom) */
util::CRandom &GameRandom()
{
    return *reinterpret_cast<util::CRandom *>(reinterpret_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x4C);
}

} /* namespace */

/* 0x4119F0 (thiscall, six stack arguments: x, y, word0C, id, byte4B, flag; ret 0x18; returns this): see CPlant.hpp. The raw flag
   byte goes to +0x49 (the base constructor gets 0 or 1). The graphicsJob is the job of word0C plus the flag byte. A zero frameCount
   divides by zero here as in the original. */
game::simulation::CPlant::CPlant(int x, int y, int word0C, int id, int byte4B, int flag)
    : SequencedDecoObject(x, y, word0C, id, static_cast<uint8_t>(flag != 0 ? 1 : 0))
{
    this->playingForward = 1;
    this->stage = static_cast<uint8_t>(flag);
    this->byte4B = static_cast<uint8_t>(byte4B);
    growthCounter = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, static_cast<int>(type));
    this->graphicsJob = static_cast<uint16_t>(job + this->stage);
    this->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob));
    if (static_cast<uint8_t>(this->buildOver) == 0) {
        RegisterForLogicUpdate(0x1F);
    } else {
        const uint32_t seed = GameRandom().Step();
        const uint32_t remainder = (seed >> 16) % this->frameCount;
        AddFlag(ObjectFlags::Bit25);
        this->animationFrame = static_cast<uint8_t>(remainder);
    }
}

game::simulation::CPlant *CC_THISCALL S4R_CPlant_ConstructPlaced(game::simulation::CPlant *self, int x, int y, int word0C, int id, int byte4B, int flag)
{
    game::simulation::CPlant *result = ::new (static_cast<void *>(self)) game::simulation::CPlant(x, y, word0C, id, byte4B, flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x18 of this function */
    return result;
}

/* 0x411EA0 (thiscall, no arguments; ret 0; virtual slot 25): see CPlant.hpp. */
void game::simulation::CPlant::LogicUpdate()
{
    const uint8_t state = this->stage;
    switch (state) {
    case 0:
    case 1:
    case 2:
        if (AddToCounter(growthCounter, 1u) >= 0x1E) {
            growthCounter = 0;
            const uint8_t next = static_cast<uint8_t>(state + 1);
            this->stage = next;
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            this->graphicsJob = (uint16_t)(job + next);
            if (next == 3) {
                AddFlag(ObjectFlags::Bit25);
                CDecoObjects::Instance().SetCellMarks(pos.X(), pos.Y(), (int)type, 0);
                return;
            }
        }
        /* 0x411F2E: with bit 0x00100000 the registration takes a delay from the anchor word at 0x5D78A8 + 8 */
        if (HasFlag(ObjectFlags::SettlerTask)) {
            const int32_t anchor = ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_FasterCropsDecrease256);
            const int32_t delay = static_cast<int32_t>(static_cast<uint32_t>(anchor) * 31u + 0x7Fu) >> 8;
            RegisterForLogicUpdate(delay);
            return;
        }
        RegisterForLogicUpdate(0x1F);
        return;
    case 4:
    case 5:
        if (AddToCounter(growthCounter, 1u) < 0x1E)
            break;
        if (type == 0xD1 || type == 0xD2) {
            /* 0x411FB8: the object is removed (0x40EA10) */
            CDecoObjects::Instance().RemoveObject((int)id);
            return;
        }
        this->animationFrame = static_cast<uint8_t>(this->animationFrame + 1);
        growthCounter = 0;
        {
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), this->graphicsJob);
            if (static_cast<uint32_t>(this->animationFrame) >= frames) {
                CDecoObjects::Instance().RemoveObject((int)id);
                return;
            }
        }
        break;
    default:
        /* state 3 and the states above 5 do nothing */
        return;
    }
    RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CPlant_LogicUpdate(game::simulation::CPlant *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::simulation::DrawRecord *S4R_CPlant_StepAndDraw(game::simulation::CPlant *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x411CA0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CPlant.hpp). The byte at +0x4B is written
   between the bytes +0x4A and the dword +0x4C. */
void game::simulation::CPlant::Dump(io::stream::TextWriter &os)
{
    this->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.PutBoolByte(this->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(this->stage); os << ' ';
    os << ' '; os << static_cast<int>(this->frameCount); os << ' ';
    os << ' '; os << static_cast<int>(this->byte4B); os << ' ';
    os << ' '; os << growthCounter; os << ' ';
}

void CC_THISCALL S4R_CPlant_Dump(game::simulation::CPlant *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x411BD0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CPlant.hpp). The interface's load
   runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1) and the fields. */
game::simulation::CPlant::CPlant(io::stream::TextReader &stream)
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
    short byte4B = 0;
    stream >> (&byte4B);
    this->byte4B = static_cast<uint8_t>(byte4B);
    int32_t lastTick = 0;
    stream >> (&lastTick);
    growthCounter = lastTick; /* the original reads a dword here */
}

game::simulation::CPlant *CC_THISCALL S4R_CPlant_ConstructForLoad(game::simulation::CPlant *self, void *stream)
{
    game::simulation::CPlant *result = ::new (static_cast<void *>(self)) game::simulation::CPlant(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
