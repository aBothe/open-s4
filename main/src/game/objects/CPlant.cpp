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
#include "UnwindGuard.hpp"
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

#define PLANT_VTBL        ((void *)0x005C2A5Cu)                 /* CPlant */

/* 0x411AF0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CPlant::ClassWord()
{
    return SlotZeroWord();
}

/* 0x411BC0 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CPlant::Destruct()
{
    vtbl = PLANT_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x411B20 (thiscall, four arguments: the source object, the new id, x, y; ret 0x10): the constructor of a grown plant.
   The source is the interface constructor's record (0x40D770). The order of the stores is the original's: the flags, the
   vtable, stage, the graphicsJob (the job of word0C plus stage, from 0x586030), the bytes copied from the source, playingForward. The
   frame has one unwind action: after the interface constructor it destructs that base. */
CPlant *CPlant::Construct(const CDecoObject *source, int id, int x, int y)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceConstruct(reinterpret_cast<const uint8_t *>(source), id, x, y);
    msvc6::UnwindGuard base([deco] { deco->DestructInterface(); }); /* unwind action 0x5B1AF0 */
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x4C) = 0;
    AddFlag(ObjectFlags::Bit25);
    vtbl = PLANT_VTBL;
    deco->stage = 3;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, this->type);
    deco->graphicsJob = (uint16_t)(job + deco->stage);
    deco->frameCount = source->frameCount;
    deco->animationFrame = source->animationFrame;
    deco->playingForward = 1;
    deco->byte4B = source->byte4B;
    base.Dismiss();
    return this;
}

/* 0x411B00 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CPlant *CPlant::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

/* 0x411FF0 (thiscall, one argument: the step, a byte; ret 4; void): virtual slot 9. See CPlant.hpp. The gfx manager is the
   global at 0x00A32A1C, read before each call as the original does. */
void CPlant::AdvanceFrames(uint8_t step)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->stage = (uint8_t)(deco->stage + step);
    this->RemoveFlag(ObjectFlags::Bit25);
    deco->animationFrame = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, this->type);
    const uint16_t frame = (uint16_t)(job + deco->stage);
    deco->graphicsJob = frame;
    gfx = resources::CGfxManager::Current();
    deco->frameCount = (uint8_t)S4R_GfxObjectFrames(gfx, frame);
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x4C) = 0;
    RegisterForLogicUpdate(0x1F);
}

}

int CC_THISCALL S4R_CPlant_ClassWord(game::simulation::CPlant *self) { return self->ClassWord(); }
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ScalarDeleting(game::simulation::CPlant *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CPlant_Destruct(game::simulation::CPlant *self) { self->Destruct(); }
game::simulation::CPlant *CC_THISCALL S4R_CPlant_Construct(game::simulation::CPlant *self, const game::simulation::CDecoObject *source, int id, int x, int y)
{
    return self->Construct(source, id, x, y);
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
    return *reinterpret_cast<const uint8_t *>(reinterpret_cast<const uint8_t *>(this) + 0x4B);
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
    CDecoObject &deco = *reinterpret_cast<CDecoObject *>(this);
    deco.AdvanceAnimation(deco.stage < 4);
    return deco.DrawImage(0x10, deco.animationFrame, 1);
}

namespace {

/* the dword at +0x4C (the header has a word there; the original reads and writes a dword) */
int32_t &Counter4C(void *obj)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x4C);
}

/* the game's random generator: the CRandom at +0x4C of the CStateGame object at 0xA32A04 (the same as CMushroom) */
util::CRandom &GameRandom()
{
    return *reinterpret_cast<util::CRandom *>(reinterpret_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x4C);
}

/* adds to the counter at +0x4C (unsigned add, as the original) and returns the new value for the signed compares */
int32_t AddCounter4C(void *obj, uint32_t add)
{
    int32_t &counter = Counter4C(obj);
    counter = static_cast<int32_t>(static_cast<uint32_t>(counter) + add);
    return counter;
}

} /* namespace */

/* 0x4119F0 (thiscall, six stack arguments: x, y, word0C, id, byte4B, flag; ret 0x18; returns this): see CPlant.hpp. The raw flag
   byte goes to +0x49 (the base constructor gets 0 or 1). The graphicsJob is the job of word0C plus the flag byte. A zero frameCount
   divides by zero here as in the original. */
game::simulation::CPlant *game::simulation::CPlant::ConstructPlaced(int x, int y, int word0C, int id, int byte4B, int flag)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->ConstructBase(x, y, word0C, id, static_cast<uint8_t>(flag != 0 ? 1 : 0));

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); }); /* unwind action 0x5B1AD0 */
    vtbl = PLANT_VTBL;
    deco->playingForward = 1;
    deco->stage = static_cast<uint8_t>(flag);
    deco->byte4B = static_cast<uint8_t>(byte4B);
    Counter4C(this) = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, static_cast<int>(type));
    deco->graphicsJob = static_cast<uint16_t>(job + deco->stage);
    deco->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob));
    if (static_cast<uint8_t>(deco->buildOver) == 0) {
        RegisterForLogicUpdate(0x1F);
    } else {
        const uint32_t seed = GameRandom().Step();
        const uint32_t remainder = (seed >> 16) % deco->frameCount;
        AddFlag(ObjectFlags::Bit25);
        deco->animationFrame = static_cast<uint8_t>(remainder);
    }
    onThrow.Dismiss();
    return this;
}

game::simulation::CPlant *CC_THISCALL S4R_CPlant_ConstructPlaced(game::simulation::CPlant *self, int x, int y, int word0C, int id, int byte4B, int flag)
{
    game::simulation::CPlant *result = self->ConstructPlaced(x, y, word0C, id, byte4B, flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x18 of this function */
    return result;
}

/* 0x411EA0 (thiscall, no arguments; ret 0; virtual slot 25): see CPlant.hpp. */
void game::simulation::CPlant::LogicUpdate()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint8_t state = deco->stage;
    switch (state) {
    case 0:
    case 1:
    case 2:
        if (AddCounter4C(this, 1u) >= 0x1E) {
            Counter4C(this) = 0;
            const uint8_t next = static_cast<uint8_t>(state + 1);
            deco->stage = next;
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->graphicsJob = (uint16_t)(job + next);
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
        if (AddCounter4C(this, 1u) < 0x1E)
            break;
        if (type == 0xD1 || type == 0xD2) {
            /* 0x411FB8: the object is removed (0x40EA10) */
            CDecoObjects::Instance().RemoveObject((int)id);
            return;
        }
        deco->animationFrame = static_cast<uint8_t>(deco->animationFrame + 1);
        Counter4C(this) = 0;
        {
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob);
            if (static_cast<uint32_t>(deco->animationFrame) >= frames) {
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
void game::simulation::CPlant::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.OutBoolByte(deco->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(deco->stage); os << ' ';
    os << ' '; os << static_cast<int>(deco->frameCount); os << ' ';
    os << ' '; os << static_cast<int>(deco->byte4B); os << ' ';
    os << ' '; os << *reinterpret_cast<int32_t *>(&deco->lastTick); os << ' ';
}

void CC_THISCALL S4R_CPlant_Dump(game::simulation::CPlant *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x411BD0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CPlant.hpp). The interface's load
   runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1) and the fields. */
game::simulation::CPlant *game::simulation::CPlant::ConstructForLoad(msvc6::IStream &stream)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceLoad(stream);

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); });
    vtbl = PLANT_VTBL;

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
    short byte4B = 0;
    stream >> (&byte4B);
    deco->byte4B = static_cast<uint8_t>(byte4B);
    int32_t lastTick = 0;
    stream >> (&lastTick);
    *reinterpret_cast<int32_t *>(&deco->lastTick) = lastTick; /* the original reads a dword here */
    onThrow.Dismiss();
    return this;
}

game::simulation::CPlant *CC_THISCALL S4R_CPlant_ConstructForLoad(game::simulation::CPlant *self, void *stream)
{
    game::simulation::CPlant *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
