/*
 * game/objects/CStone.cpp - the class word (0x412730), the scalar deleting destructor (0x412740) and the destructor helper (0x4127E0)
 * of CStone (CStone.hpp).
 */
#include "s4.h"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/objects/CStone.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/BuildOverRule.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define STONE_VTBL        ((void *)0x005C2CF4)                 /* CStone */
#define STONE_CLASS_WORD  GAME_VAR(int, 0x00626CC4)            /* the dword returned by slot 0 */

/* 0x412730 (thiscall, no arguments; ret 0): virtual slot 0 */
int CStone::ClassWord()
{
    return STONE_CLASS_WORD;
}

/* 0x4127E0 (thiscall, no arguments; ret 0): the vtable store; a stone that cannot be built over (buildOver 0, TooBig) clears
   the terrain byte of its cell (ObjectBase::CellIndex, 0x472930); then the decorative interface's destructor (0x40D800). */
void CStone::Destruct()
{
    vtbl = STONE_VTBL;
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    if (deco->buildOver == BuildOverRule::TooBig) {
        unsigned cell = CellIndex();
        game::map::Landscape::Get().LevelBytes()[cell] = 0;
    }
    deco->DestructInterface();
}

/* 0x412740 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CStone *CStone::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CStone_ClassWord(game::simulation::CStone *self) { return self->ClassWord(); }
game::simulation::CStone *CC_THISCALL S4R_CStone_ScalarDeleting(game::simulation::CStone *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CStone_Destruct(game::simulation::CStone *self) { self->Destruct(); }

/* 0x412AB0 (thiscall, no arguments; ret 0; virtual slot 15): the constant 32 */
int32_t game::simulation::CStone::ReturnThirtyTwo()
{
    return 32;
}

int32_t CC_THISCALL S4R_CStone_ReturnThirtyTwo(game::simulation::CStone *self)
{
    const int32_t result = self->ReturnThirtyTwo();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x412AA0 (thiscall, one argument, unused; ret 4; virtual slot 28): the word at +0x0C, zero-extended */
uint16_t game::simulation::CStone::ReturnWord0C(int32_t unused)
{
    (void)unused;
    return *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(this) + 0x0C);
}

int32_t CC_THISCALL S4R_CStone_ReturnWord0C(game::simulation::CStone *self, int32_t unused)
{
    const int32_t result = self->ReturnWord0C(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CStone::LogicUpdate()
{
    /* the stone has no tick work: the original at 0x412A00 is a bare ret */
}

void CC_THISCALL S4R_CStone_LogicUpdate(game::simulation::CStone *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

void game::simulation::CStone::NoOpSlot8(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_CStone_NoOpSlot8(game::simulation::CStone *self, int32_t unused)
{
    self->NoOpSlot8(unused);
    S4R_NO_TAIL_JUMP();
}

void game::simulation::CStone::NoOpSlot29()
{
}

/* 0x4129A0 (thiscall, no arguments; ret 0; virtual slot 5): the health byte (+0x21) zero returns 0. Otherwise GfxGetObjectImage on
   the manager at 0xA32A1C with the image 0x732C98, job = the word at +0x26, frame 0 and dir = the byte; then 0x732F60 = 0x10,
   0x732CAE = 0, 0x732F62 = 1 when (field14 & 0x80100) == 0x100 (else 0), and the result is 0x732C98. The name is a guess. */
uint32_t game::simulation::CStone::StepAndDraw()
{
    const uint8_t byte21 = health;
    if (byte21 == 0)
        return 0;
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    resources::CGfxManager *manager = resources::CGfxManager::Current();
    S4R_GfxGetObjectImage(manager, reinterpret_cast<resources::GfxImage *>(uintptr_t(draw::kRecordBlock)), deco->word26, 0, byte21);
    GAME_VAR(uint8_t, draw::kKind) = 0x10;
    const ObjectFlags flags = this->flags & (ObjectFlags::Visible | ObjectFlags::Hidden);
    GAME_VAR(uint8_t, draw::kStateKind) = 0;
    GAME_VAR(uint8_t, draw::kFlag) = (flags == ObjectFlags::Visible) ? 1 : 0;
    return draw::kRecordBlock;
}

uint32_t CC_THISCALL S4R_CStone_StepAndDraw(game::simulation::CStone *self)
{
    const uint32_t result = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CStone_NoOpSlot29(game::simulation::CStone *self)
{
    self->NoOpSlot29();
    S4R_NO_TAIL_JUMP();
}

/* 0x412A10 (thiscall, one argument, unused; ret 4; virtual slot 9): the count (the health byte) goes down by one. Zero: 0x40EA10
   (thiscall on the deco manager 0x682A38, the id as its argument) removes the object. Otherwise the terrain byte of the cell takes
   the new count in its low nibble, keeping the high nibble of the old byte, and SetCellMarks(x, y, word0C, count) runs at the
   position (x the low word, y the high word, signed). */
void game::simulation::CStone::CountDown(int32_t unused)
{
    (void)unused;
    const uint8_t terrainHigh = (uint8_t)(game::map::Landscape::Get().LevelBytes()[CellIndex()] & 0xF0);
    const uint8_t left = (uint8_t)(health - 1);
    health = left;
    if (left == 0) {
        ((void (CC_THISCALL *)(void *, int))0x0040EA10)(&CDecoObjects::Instance(), (int)id);
        return;
    }
    const unsigned cell = CellIndex();
    game::map::Landscape::Get().LevelBytes()[cell] = (uint8_t)(left | terrainHigh);
    CDecoObjects::Instance().SetCellMarks(pos.X(), pos.Y(), (int)type, (int)left);
}

void CC_THISCALL S4R_CStone_CountDown(game::simulation::CStone *self, int32_t unused)
{
    self->CountDown(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x4128C0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CStone.hpp). The interface's record, then 1. */
void game::simulation::CStone::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os.OutSpace(); os << 1u; os.OutSpace();
}

void CC_THISCALL S4R_CStone_Dump(game::simulation::CStone *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
