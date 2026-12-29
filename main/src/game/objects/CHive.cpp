/*
 * game/objects/CHive.cpp - the class word (0x410C50), the scalar deleting destructor (0x410C60) and the destructor helper (0x410CE0)
 * of CHive (CHive.hpp).
 */
#include "game/RingStepTable.hpp"
#include "game/movement/WalkTables.hpp"
#include "s4.h"
#include "game/objects/CHive.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "game/CGameType.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/simulation/CObjectList.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define HIVE_VTBL       ((void *)0x005C27C4u)                  /* CHive */

/* 0x410C50 (thiscall, no arguments; ret 0): virtual slot 0 */
int CHive::ClassWord()
{
    return SlotZeroWord();
}

/* 0x410CE0 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CHive::Destruct()
{
    vtbl = HIVE_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x410C60 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CHive *CHive::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CHive_ClassWord(game::simulation::CHive *self) { return self->ClassWord(); }
game::simulation::CHive *CC_THISCALL S4R_CHive_ScalarDeleting(game::simulation::CHive *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CHive_Destruct(game::simulation::CHive *self) { self->Destruct(); }

/* 0x411260 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CHive::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CHive_ReturnOne(game::simulation::CHive *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x410F40 (thiscall, no arguments; ret 0; virtual slot 5): the time dword at +0x2C takes the game tick (the dword at +0x20 of the
   clock); a nonzero difference moves the counter at +0x24 to (counter + delta) modulo the period at +0x4A. Then the draw record
   0x732C98 is filled (kind 0x10, the draw flag) and returned in eax. */
game::simulation::DrawRecord *game::simulation::CHive::StepAndDraw()
{
    CDecoObject &deco = *reinterpret_cast<CDecoObject *>(this);
    deco.AdvanceAnimation(true);
    return deco.DrawImage(0x10, deco.animationFrame, 1);
}

namespace {

/* the start index of the ring scan: the word at 0x66E5C4 (read as a dword, masked to 16 bits by the caller) */
uint32_t RingStartIndexDword() { return GAME_VAR(uint32_t, ::game::RingStepTable::Bytes(0x0Cu)); }

} /* namespace */

/* 0x411270 (thiscall, no arguments; ret 0; bool in al): see CHive.hpp. The start index is the word at 0x66E5C4 (read as a dword and
   masked to 16 bits); the 80 ring offsets from it are tested, as the original (the index does not wrap). The offsets are signed
   bytes: dx at 0x66E6EC + 4i, dy at 0x66E6ED + 4i. The position is the packed dword of +0x18 (x the low word, unsigned; y the high
   word, signed); both coordinates must be below the width (0x6829A8) as unsigned values. The cell word is the index into the
   shared table, its object must be a deco object (kind byte 0x20) and its type is passed to animals::IsAnimalTypeId. */
bool game::simulation::CHive::HasAnimalNeighbour()
{
    const uint32_t start = RingStartIndexDword() & 0xFFFFu;
    const uint32_t end = start + 0x50u;
    const int8_t *ring = game::movement::WalkTables::Spiral();
    for (uint32_t i = start; i < end; ++i) {
        const int32_t dx = ring[4 * i];
        const int32_t dy = ring[4 * i + 1];
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
        const int32_t x = static_cast<int32_t>(packed & 0xFFFFu) + dx;
        const int32_t y = (static_cast<int32_t>(packed) >> 16) + dy;
        const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        if (static_cast<uint32_t>(y) >= width || static_cast<uint32_t>(x) >= width)
            continue;
        const uint32_t index = static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x);
        const uint16_t cell = game::map::Landscape::Get().ObjectStore()[index];
        ObjectBase *const obj = CObjectList::Instance()[cell];
        if (obj == nullptr || obj->kind != ObjectKind::DecoObject)
            continue;
        if (game::animals::IsAnimalTypeId(static_cast<int>(obj->type)))
            return true;
    }
    return false;
}

bool CC_THISCALL S4R_CHive_HasAnimalNeighbour(game::simulation::CHive *self)
{
    const bool result = self->HasAnimalNeighbour();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4111B0 (thiscall, one argument, unused; ret 4; virtual slot 8): one roll of the game's random generator (CGameType at
   0xA326C0). When the upper word of the new seed is at most 0x1000 (unsigned, (seed & 0xFFFF0000) <= 0x10000000) the hive registers
   for the logic update (0x1F) and nothing else happens. Otherwise bit 0x02000000 is cleared and the predicate 0x411270 (thiscall, no
   arguments, bool) decides the restart: true sets stage to 1, false to 0 and the word at +0x26 becomes the sequence job of word0C
   plus one for false. Both paths zero animationFrame and set frameCount to the object frames of graphicsJob. The name is a guess. */
void game::simulation::CHive::RollSequence(int32_t unused)
{
    (void)unused;
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint32_t roll = game::CGameType::Current()->NextRandom();
    if ((roll & 0xFFFF0000u) <= 0x10000000u) {
        RegisterForLogicUpdate(0x1F);
        return;
    }
    RemoveFlag(ObjectFlags::Bit25);
    const bool first = HasAnimalNeighbour();
    deco->stage = first ? 1 : 0;
    deco->animationFrame = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    uint32_t value = S4R_GfxObjectFirstJob(gfx, (int)type);
    if (!first)
        value += 1;
    deco->graphicsJob = (uint16_t)value;
    deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (unsigned)(uint16_t)value);
}

void CC_THISCALL S4R_CHive_RollSequence(game::simulation::CHive *self, int32_t unused)
{
    self->RollSequence(unused);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the dword at +0x4C (the header has a word there; the original reads and writes a dword) */
int32_t &Counter4C(void *obj)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x4C);
}

/* the dword at +0x50 (past the decorative layout; state 3 counts it down) */
int32_t &Field50(void *obj)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x50);
}

/* adds to the counter at +0x4C (unsigned add, as the original) and returns the new value for the signed compares */
int32_t AddCounter4C(void *obj, uint32_t add)
{
    int32_t &counter = Counter4C(obj);
    counter = static_cast<int32_t>(static_cast<uint32_t>(counter) + add);
    return counter;
}

} /* namespace */

/* 0x410FC0 (thiscall, no arguments; ret 0; virtual slot 25): see CHive.hpp. The end of each case is the registration with 0x1F
   (0x470C70); the default and the delete path return before it. The eax left at the ret is the last callee's, not a value. */
void game::simulation::CHive::LogicUpdate()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const int32_t step = HasAnimalNeighbour() ? 3 : 1;
    const uint8_t state = deco->stage;
    switch (state) {
    case 0:
        if (AddCounter4C(this, static_cast<uint32_t>(step)) >= 0x14) {
            Counter4C(this) = 0;
            deco->stage = static_cast<uint8_t>(state + 1);
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->graphicsJob = (uint16_t)job;
            deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)job);
        }
        break;
    case 1:
        if (AddCounter4C(this, static_cast<uint32_t>(step)) >= 0x14) {
            Counter4C(this) = 0;
            deco->stage = static_cast<uint8_t>(state + 1);
        }
        break;
    case 2:
        if (AddCounter4C(this, static_cast<uint32_t>(step)) >= 0x14) {
            Counter4C(this) = 0;
            deco->animationFrame = 0;
            deco->stage = static_cast<uint8_t>(state + 1);
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->graphicsJob = (uint16_t)(job + 1);
            deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)(job + 1));
            AddFlag(ObjectFlags::Bit25);
        }
        break;
    case 3: {
        const int32_t remaining = static_cast<int32_t>(static_cast<uint32_t>(Field50(this)) - 1u);
        Field50(this) = remaining;
        if (remaining <= 0) {
            RemoveFlag(ObjectFlags::Bit25);
            deco->stage = static_cast<uint8_t>(state + 1);
            deco->animationFrame = 0;
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->graphicsJob = (uint16_t)(job + 2);
            deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)(job + 2));
        }
        break;
    }
    case 4:
        if (AddCounter4C(this, 1u) >= 0x14) {
            Counter4C(this) = 0;
            deco->animationFrame = 0;
            deco->stage = static_cast<uint8_t>(state + 1);
            const uint32_t job = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type);
            deco->graphicsJob = (uint16_t)(job + 3);
            deco->frameCount = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)(job + 3));
        }
        break;
    case 5:
        if (AddCounter4C(this, 1u) >= 0x14) {
            deco->animationFrame = static_cast<uint8_t>(deco->animationFrame + 1);
            Counter4C(this) = 0;
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->graphicsJob);
            if (static_cast<uint32_t>(deco->animationFrame) >= frames) {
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

void CC_THISCALL S4R_CHive_LogicUpdate(game::simulation::CHive *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::simulation::DrawRecord *S4R_CHive_StepAndDraw(game::simulation::CHive *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x410B70 (thiscall, five arguments: x, y, word0C, id, flag; ret 0x14; returns this): see CHive.hpp. The flag byte stored at +0x49 is
   the raw argument (ebx, not normalised); the base constructor gets 0 or 1 (setne). */
game::simulation::CHive *game::simulation::CHive::ConstructPlaced(int x, int y, int word0C, int id, int flag)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->ConstructBase(x, y, word0C, id, static_cast<uint8_t>(flag != 0 ? 1 : 0));

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); });
    vtbl = HIVE_VTBL;
    Field50(this) = 0x196;
    deco->playingForward = 1;
    deco->stage = static_cast<uint8_t>(flag);
    Counter4C(this) = 0;

    const bool animalNear = HasAnimalNeighbour();
    uint32_t value = 0;
    if (animalNear) {
        deco->stage = static_cast<uint8_t>(deco->stage + 1);
        value = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), static_cast<int>(type));
    } else {
        value = S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), static_cast<int>(type)) + 1;
    }
    deco->graphicsJob = static_cast<uint16_t>(value);
    deco->frameCount = static_cast<uint8_t>(S4R_GfxObjectFrames(resources::CGfxManager::Current(), static_cast<uint16_t>(value)));
    RegisterForLogicUpdate(0x1F);
    deco->animationFrame = 0;
    onThrow.Dismiss();
    return this;
}

CC_THISCALL game::simulation::CHive *S4R_CHive_ConstructPlaced(game::simulation::CHive *self, int x, int y, int word0C, int id, int flag)
{
    game::simulation::CHive *result = self->ConstructPlaced(x, y, word0C, id, flag);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x14 of this function */
    return result;
}

/* 0x410CF0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, the mirror of CPlant::ConstructForLoad
   (CPlant.cpp), with the dword at +0x50 after the dword at +0x4C. The interface's load runs first; its unwind action is
   DestructInterface (0x40D800). Then the vptr, the version (must be 1; else ThrowInvalidEntityVersion), the bool at +0x48, the shorts at
   +0x49 and +0x4A, the dwords at +0x4C and +0x50. */
game::simulation::CHive *game::simulation::CHive::ConstructForLoad(msvc6::IStream &stream)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceLoad(stream);

    msvc6::UnwindGuard onThrow([deco] { deco->DestructInterface(); });
    vtbl = HIVE_VTBL;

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
    int32_t counter4C = 0;
    stream >> (&counter4C);
    Counter4C(this) = counter4C;
    int32_t field50 = 0;
    stream >> (&field50);
    Field50(this) = field50;
    onThrow.Dismiss();
    return this;
}

game::simulation::CHive *CC_THISCALL S4R_CHive_ConstructForLoad(game::simulation::CHive *self, void *stream)
{
    game::simulation::CHive *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x410DC0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CHive.hpp). The callers ignore the eax
   left at the ret; the last write to eax is the stream's, not a value. */
void game::simulation::CHive::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.OutBoolByte(deco->playingForward); os << ' ';
    os << ' '; os << static_cast<int>(deco->stage); os << ' ';
    os << ' '; os << static_cast<int>(deco->frameCount); os << ' ';
    os << ' '; os << Counter4C(this); os << ' ';
    os << ' '; os << Field50(this); os << ' ';
}

void CC_THISCALL S4R_CHive_Dump(game::simulation::CHive *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
