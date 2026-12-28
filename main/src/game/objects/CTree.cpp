/**
 * @file CTree.cpp
 * @brief CTree (namespace game::simulation)
 * @details
 *   CTree, partly rebuilt: the class word 0x412C30, the scalar deleting destructor 0x412C40 and the destructor helper 0x412C60. The constructor 0x412C70 (Construct, not yet tested in game), load 0x412D00 (EH frame) and save 0x412DC0 stay original.
 */

/*
 * game/objects/CTree.cpp - the class word (0x412C30), the scalar deleting destructor (0x412C40) and the destructor helper (0x412C60)
 * of CTree (CTree.hpp).
 */
#include "engine/ExeImage.hpp"
#include "UnwindGuard.hpp"
#include "s4.h"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CTree.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "game/map/CFogging.hpp"
#include "util/CRandom.hpp"
#include "game/states/CStateGame.hpp"

namespace game::simulation {

#define TREE_VTBL        ((void *)EXE_ADDRESS(0x005C2E44))                 /* CTree */

/* 0x412C30 (thiscall, no arguments; ret 0): virtual slot 0 */
int CTree::ClassWord()
{
    return SlotZeroWord();
}

/* 0x412C60 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CTree::Destruct()
{
    vtbl = TREE_VTBL;
    /* the decorative objects share one destructor body (CDecoObject::DestructInterface); the layout of CTree is the same */
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x412C70 (thiscall, four arguments: the source object, the new id, x, y; ret 0x10): the constructor of a tree. See CTree.hpp.
   The frame has one unwind action: after the interface constructor it destructs that base. */
CTree *CTree::Construct(const CDecoObject *source, int id, int x, int y)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceConstruct(reinterpret_cast<const uint8_t *>(source), id, x, y);
    msvc6::UnwindGuard base([deco] { deco->DestructInterface(); }); /* unwind action 0x5B1C10 */
    vtbl = TREE_VTBL;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x4C) = 0;
    deco->stage = 3;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, this->type);
    deco->graphicsJob = (uint16_t)(job + deco->stage);
    deco->frameCount = source->frameCount;
    deco->animationFrame = source->animationFrame;
    deco->playingForward = 1;
    base.Dismiss();
    return this;
}

/* 0x412C40 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CTree *CTree::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CTree_ClassWord(game::simulation::CTree *self) { return self->ClassWord(); }
game::simulation::CTree *CC_THISCALL S4R_CTree_ScalarDeleting(game::simulation::CTree *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CTree_Destruct(game::simulation::CTree *self) { self->Destruct(); }
game::simulation::CTree *CC_THISCALL S4R_CTree_Construct(game::simulation::CTree *self, const game::simulation::CDecoObject *source, int id, int x, int y)
{
    return self->Construct(source, id, x, y);
}

/* 0x413280 (thiscall, no arguments; ret 0; virtual slot 15): the constant 22 */
int32_t game::simulation::CTree::ReturnTwentyTwo()
{
    return 22;
}

int32_t CC_THISCALL S4R_CTree_ReturnTwentyTwo(game::simulation::CTree *self)
{
    const int32_t result = self->ReturnTwentyTwo();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x413240 (thiscall, one argument: the flag; ret 4; virtual slot 28): see CTree.hpp. The decorative fields are read through
   CDecoObject (the same layout): buildOver at +0x44, stage at +0x49; the word at +0x0C is the one LookupWord0C falls back to. */
int32_t game::simulation::CTree::ResolveWord0C(int32_t flag)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const int32_t objectType = this->type;
    const int32_t found = deco->LookupWord0C((flag & 0xFF) != 0);
    if (found == objectType)
        return found;
    if (static_cast<uint8_t>(deco->buildOver) != 0)
        return found;
    if (deco->stage == 1)
        return objectType;
    return 0;
}

int32_t CC_THISCALL S4R_CTree_ResolveWord0C(game::simulation::CTree *self, int32_t flag)
{
    const int32_t result = self->ResolveWord0C(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x413230 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CTree::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CTree_ReturnOne(game::simulation::CTree *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the terrain byte per cell: the map's level bytes (TERRAIN_VAR in CAnimalManager_View.cpp) */
/* the graphics manager (the global object at 0xA32A1C, as in CPlant.cpp) */

/* 0x4131A0 (thiscall, one argument, not read; ret 4): virtual slot 8. See CTree.hpp. Field names as in CDecoObject. */
void game::simulation::CTree::AdvanceStage(int32_t unused)
{
    (void)unused;
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    if (deco->stage == 3) {
        const unsigned cell = CellIndex();
        game::map::Landscape::Get().LevelBytes()[cell] = 0;
    }
    const uint32_t sequence = this->type;
    deco->stage = (uint8_t)(deco->stage + 1);
    deco->animationFrame = 0;
    const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)sequence);
    deco->graphicsJob = (uint16_t)(job + deco->stage);
    const uint32_t frame = (job + deco->stage) & 0xFFFF;
    deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), frame);
    if (deco->stage == 4)
        RegisterForLogicUpdate((int)deco->frameCount - 1);
    if (deco->stage == 9)
        RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CTree_AdvanceStage(game::simulation::CTree *self, int32_t unused)
{
    self->AdvanceStage(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x412F20 (thiscall, no arguments; ret 0; virtual slot 5): the time dword at +0x2C takes the game tick; a nonzero difference
   moves the counter at +0x24 modulo the period at +0x4A, but not while stage is 10. Then the draw record 0x732C98 is filled:
   kind = the object's kind when stage is 3, else 0x10; the draw flag. Returns the record's address (mov eax, 0x732C98 at
   0x412FA6). */
game::simulation::DrawRecord *game::simulation::CTree::StepAndDraw()
{
    CDecoObject &deco = *reinterpret_cast<CDecoObject *>(this);
    deco.AdvanceAnimation(deco.stage != 10);
    return deco.DrawImage(deco.stage == 3 ? static_cast<uint8_t>(kind) : 0x10, deco.animationFrame, 1);
}

namespace {

/* the dword at +0x4C (the header has a word there; the original reads and writes a dword) */
int32_t &Counter4C(void *obj)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x4C);
}

/* adds to the counter at +0x4C (unsigned add, as the original) and returns the new value for the signed compares */
int32_t AddCounter4C(void *obj, uint32_t add)
{
    int32_t &counter = Counter4C(obj);
    counter = static_cast<int32_t>(static_cast<uint32_t>(counter) + add);
    return counter;
}

/* the view object at 0x66063C (CFogging): its virtual slot 8 (+0x20) with (x, y); the bool is in al (callee cleans) */
bool FogCellTest(int32_t x, int32_t y)
{
    void *fog = static_cast<void *>(game::map::CFogging::Current());
    void **vtbl = *reinterpret_cast<void ***>(fog);
    return ((bool (CC_THISCALL *)(void *, int32_t, int32_t))(uintptr_t)vtbl[8])(fog, x, y);
}

/* the game's random generator: the CRandom at +0x4C of the CStateGame object at 0xA32A04 (the same as CMushroom) */
util::CRandom &GameRandom()
{
    return *reinterpret_cast<util::CRandom *>(reinterpret_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x4C);
}

} /* namespace */

/* 0x412B40 (thiscall, five stack arguments: x, y, word0C, id, flag; ret 0x14; returns this): see CTree.hpp. The raw flag byte goes
   to +0x49 (the callers pass 3 or 0). Unlike the plant, no flag bit and no byte4B are set. */
game::simulation::CTree *game::simulation::CTree::ConstructPlaced(int x, int y, int word0C, int id, int flag)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->ConstructBase(x, y, word0C, id, static_cast<uint8_t>(flag != 0 ? 1 : 0));

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); }); /* unwind action 0x5B1BF0 */
    vtbl = TREE_VTBL;
    deco->playingForward = 1;
    deco->stage = static_cast<uint8_t>(flag);
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxObjectFirstJob(gfx, static_cast<int>(type));
    deco->graphicsJob = static_cast<uint16_t>(job + deco->stage);
    deco->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob));
    Counter4C(this) = 0;
    if (static_cast<uint8_t>(deco->buildOver) == 0) {
        RegisterForLogicUpdate(0x1F);
    } else {
        const uint32_t seed = GameRandom().Step();
        deco->animationFrame = static_cast<uint8_t>((seed >> 16) % deco->frameCount);
    }
    onThrow.Dismiss();
    return this;
}

game::simulation::CTree *CC_THISCALL S4R_CTree_ConstructPlaced(game::simulation::CTree *self, int x, int y, int word0C, int id, int flag)
{
    game::simulation::CTree *result = self->ConstructPlaced(x, y, word0C, id, flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x14 of this function */
    return result;
}

/* 0x412FB0 (thiscall, no arguments; ret 0; virtual slot 25): see CTree.hpp. The state index table and the case targets are the
   original's. Only the state-3 path of states 0 to 2 and the removal path of state 10 return before the registration with 0x1F;
   state 4 returns after the sound. */
void game::simulation::CTree::LogicUpdate()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint8_t state = deco->stage;
    switch (state) {
    case 0:
    case 1:
    case 2:
        if (AddCounter4C(this, 1u) >= 0x28) {
            Counter4C(this) = 0;
            const uint8_t next = static_cast<uint8_t>(state + 1);
            deco->stage = next;
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->graphicsJob = (uint16_t)(job + next);
            if (next == 3) {
                /* the cell's level byte becomes 0x71 (x plus y times the map size), then the cell marks */
                const game::map::Landscape land = game::map::Landscape::Get();
                land.LevelBytes()[pos.X() + pos.Y() * land.Size()] = 0x71;
                CDecoObjects::Instance().SetCellMarks(pos.X(), pos.Y(), (int)type, 0);
                return;
            }
        }
        break;
    case 4: {
        const uint8_t next = static_cast<uint8_t>(state + 1);
        deco->stage = next;
        Counter4C(this) = 0;
        deco->animationFrame = 0;
        const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
        deco->graphicsJob = (uint16_t)(job + next);
        deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob);
        if (FogCellTest(pos.X(), pos.Y()))
            S4R_CSoundManager_PlaySoundFXAt(resources::CSoundManager::Current(), 0x60, pos.X(), pos.Y(), 0);
        return;
    }
    case 9:
        if (AddCounter4C(this, 1u) >= 2) {
            const uint8_t next = static_cast<uint8_t>(state + 1);
            Counter4C(this) = 0;
            deco->animationFrame = 0;
            deco->stage = next;
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->frameCount = 1;
            deco->graphicsJob = (uint16_t)(job + next);
        }
        break;
    case 10:
        if (AddCounter4C(this, 1u) >= 2) {
            deco->animationFrame = static_cast<uint8_t>(deco->animationFrame + 1);
            Counter4C(this) = 0;
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob);
            const int32_t limit = static_cast<int32_t>(frames) - 1;
            if (static_cast<int32_t>(deco->animationFrame) > limit) {
                /* the object is removed: the deco manager's removal (0x40EA10, thiscall, the id) */
                CDecoObjects::Instance().RemoveObject((int)id);
                return;
            }
        }
        break;
    default:
        /* states 3, 5 to 8 and above 10 do nothing */
        return;
    }
    RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CTree_LogicUpdate(game::simulation::CTree *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::simulation::DrawRecord *S4R_CTree_StepAndDraw(game::simulation::CTree *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x413220 (thiscall, one argument, unused; ret 4; virtual slot 9): calls the virtual slot 8 of the object (VFUNC, 0x20 in the
   vtable) with the argument 1; the argument of this slot is not read. */
void game::simulation::CTree::ForwardStep(int32_t unused)
{
    (void)unused;
    CallSubHealth(1);
}

void CC_THISCALL S4R_CTree_ForwardStep(game::simulation::CTree *self, int32_t unused)
{
    self->ForwardStep(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x412DC0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CTree.hpp). The dword at +0x4C is read as
   a dword: the decorative lastTick and the two bytes after it. */
void game::simulation::CTree::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.OutBoolByte(deco->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(deco->stage); os << ' ';
    os << ' '; os << static_cast<int>(deco->frameCount); os << ' ';
    os << ' '; os << *reinterpret_cast<int32_t *>(&deco->lastTick); os << ' ';
}

void CC_THISCALL S4R_CTree_Dump(game::simulation::CTree *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x412D00 (thiscall, one argument: the stream; ret 4; returns this): the load constructor (see CTree.hpp). The interface's load
   runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1) and the fields. */
game::simulation::CTree *game::simulation::CTree::ConstructForLoad(msvc6::IStream &stream)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceLoad(stream);

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); });
    vtbl = TREE_VTBL;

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

game::simulation::CTree *CC_THISCALL S4R_CTree_ConstructForLoad(game::simulation::CTree *self, void *stream)
{
    game::simulation::CTree *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
