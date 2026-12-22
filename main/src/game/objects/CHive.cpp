/*
 * game/objects/CHive.cpp - the class word (0x410C50), the scalar deleting destructor (0x410C60) and the destructor helper (0x410CE0)
 * of CHive (CHive.hpp).
 */
#include "s4.h"
#include "game/objects/CHive.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/CGameClock.hpp"
#include "game/CGameType.hpp"
#include "resources/CGfxManager.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define HIVE_VTBL       ((void *)0x005C27C4)                  /* CHive */
#define HIVE_CLASS_WORD  GAME_VAR(int, 0x00626C48)             /* the dword returned by slot 0 */

/* 0x410C50 (thiscall, no arguments; ret 0): virtual slot 0 */
int CHive::ClassWord()
{
    return HIVE_CLASS_WORD;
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
void *game::simulation::CHive::Tick()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t delta = now - deco->dword2C;
    deco->dword2C = now;
    if (delta != 0)
        deco->byte24 = (uint8_t)(((uint32_t)deco->byte24 + delta) % deco->byte4A);
    S4R_GfxGetObjectImage(resources::CGfxManager::Current(),
                          reinterpret_cast<resources::GfxImage *>(uintptr_t(draw::kRecordBlock)), deco->word26, deco->byte24, 1);
    GAME_VAR(uint8_t, draw::kKind) = 0x10;
    GAME_VAR(uint8_t, draw::kStateKind) = 0;
    GAME_VAR(uint8_t, draw::kFlag) = ((flags & (ObjectFlags::Visible | ObjectFlags::Hidden)) == ObjectFlags::Visible) ? 1 : 0;
    return reinterpret_cast<void *>(uintptr_t(draw::kRecordBlock));
}

/* 0x4111B0 (thiscall, one argument, unused; ret 4; virtual slot 8): one roll of the game's random generator (CGameType at
   0xA326C0). When the upper word of the new seed is at most 0x1000 (unsigned, (seed & 0xFFFF0000) <= 0x10000000) the hive registers
   for the logic update (0x1F) and nothing else happens. Otherwise bit 0x02000000 is cleared and the predicate 0x411270 (thiscall, no
   arguments, bool) decides the restart: true sets flag49 to 1, false to 0 and the word at +0x26 becomes the sequence job of word0C
   plus one for false. Both paths zero byte24 and set byte4A to the object frames of word26. The name is a guess. */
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
    const bool first = ((bool (CC_THISCALL *)(void *))0x00411270)(this);
    deco->flag49 = first ? 1 : 0;
    deco->byte24 = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    uint32_t value = S4R_GfxSeqJob5(gfx, (int)type);
    if (!first)
        value += 1;
    deco->word26 = (uint16_t)value;
    deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (unsigned)(uint16_t)value);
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
    const int32_t step = ((bool (CC_THISCALL *)(void *))0x00411270)(this) ? 3 : 1;
    const uint8_t state = deco->flag49;
    switch (state) {
    case 0:
        if (AddCounter4C(this, static_cast<uint32_t>(step)) >= 0x14) {
            Counter4C(this) = 0;
            deco->flag49 = static_cast<uint8_t>(state + 1);
            const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
            deco->word26 = (uint16_t)job;
            deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)job);
        }
        break;
    case 1:
        if (AddCounter4C(this, static_cast<uint32_t>(step)) >= 0x14) {
            Counter4C(this) = 0;
            deco->flag49 = static_cast<uint8_t>(state + 1);
        }
        break;
    case 2:
        if (AddCounter4C(this, static_cast<uint32_t>(step)) >= 0x14) {
            Counter4C(this) = 0;
            deco->byte24 = 0;
            deco->flag49 = static_cast<uint8_t>(state + 1);
            const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
            deco->word26 = (uint16_t)(job + 1);
            deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)(job + 1));
            AddFlag(ObjectFlags::Bit25);
        }
        break;
    case 3: {
        const int32_t remaining = static_cast<int32_t>(static_cast<uint32_t>(Field50(this)) - 1u);
        Field50(this) = remaining;
        if (remaining <= 0) {
            RemoveFlag(ObjectFlags::Bit25);
            deco->flag49 = static_cast<uint8_t>(state + 1);
            deco->byte24 = 0;
            const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
            deco->word26 = (uint16_t)(job + 2);
            deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)(job + 2));
        }
        break;
    }
    case 4:
        if (AddCounter4C(this, 1u) >= 0x14) {
            Counter4C(this) = 0;
            deco->byte24 = 0;
            deco->flag49 = static_cast<uint8_t>(state + 1);
            const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
            deco->word26 = (uint16_t)(job + 3);
            deco->byte4A = (uint8_t)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (uint16_t)(job + 3));
        }
        break;
    case 5:
        if (AddCounter4C(this, 1u) >= 0x14) {
            deco->byte24 = static_cast<uint8_t>(deco->byte24 + 1);
            Counter4C(this) = 0;
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->word26);
            if (static_cast<uint32_t>(deco->byte24) >= frames) {
                /* the object is removed: the deco manager's removal (0x40EA10, thiscall, the id) */
                ((void (CC_THISCALL *)(void *, int))0x0040EA10)(&CDecoObjects::Instance(), (int)id);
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

void *CC_THISCALL S4R_CHive_Tick(game::simulation::CHive *self)
{
    void *result = self->Tick();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x410DC0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CHive.hpp). The callers ignore the eax
   left at the ret; the last write to eax is the stream's, not a value. */
void game::simulation::CHive::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os.OutSpace(); os << 1u; os.OutSpace();
    os.OutSpace(); os.OutBoolByte(deco->flag48); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(deco->flag49); os.OutSpace();
    os.OutSpace(); os << static_cast<int>(deco->byte4A); os.OutSpace();
    os.OutSpace(); os << Counter4C(this); os.OutSpace();
    os.OutSpace(); os << Field50(this); os.OutSpace();
}

void CC_THISCALL S4R_CHive_Dump(game::simulation::CHive *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
