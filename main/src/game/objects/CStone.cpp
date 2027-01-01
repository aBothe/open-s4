/*
 * game/objects/CStone.cpp - the class word (0x412730), the scalar deleting destructor (0x412740) and the destructor helper (0x4127E0)
 * of CStone (CStone.hpp).
 */
#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CStone.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/BuildOverRule.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

int CStone::SaveClassId() { return ClassWord(); }
void CStone::WriteSaveRecord(io::stream::TextWriter &stream) { Dump(stream); }
DrawRecord *CStone::UpdateImage() { return StepAndDraw(); }
void CStone::ApplyDamage(int amount) { NoOpSlot8(amount); }
void CStone::EntitySlot9(int value) { CountDown(value); }
unsigned CStone::EntitySlot15() { return static_cast<unsigned>(ReturnThirtyTwo()); }
int32_t CStone::EntitySlot28(int32_t value) { return ReturnWord0C(value); }
void CStone::TickLogic() { LogicUpdate(); }
void CStone::EntitySlot29() { NoOpSlot29(); }
void CStone::operator delete(void *block) { CDecoObjects::FreeBlock(block); }


/* 0x412730 (thiscall, no arguments; ret 0): virtual slot 0 */
int CStone::ClassWord()
{
    return StoredClassWord();
}

/* 0x4127E0 (thiscall, no arguments; ret 0): the vtable store; a stone that cannot be built over (buildOver 0, TooBig) clears
   the terrain byte of its cell (ObjectBase::CellIndex, 0x472930); then the decorative interface's destructor (0x40D800). */
CStone::~CStone()
{
    if (buildOver == BuildOverRule::TooBig) {
        unsigned cell = CellIndex();
        game::map::Landscape::Get().LevelBytes()[cell] = 0;
    }
}

}

int CC_THISCALL S4R_CStone_ClassWord(game::simulation::CStone *self) { return self->ClassWord(); }
game::simulation::CStone *CC_THISCALL S4R_CStone_ScalarDeleting(game::simulation::CStone *self, unsigned flags)
{
    self->CStone::~CStone();
    if ((flags & 1) != 0)
        game::simulation::CStone::operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStone_Destruct(game::simulation::CStone *self) { self->CStone::~CStone(); S4R_NO_TAIL_JUMP(); }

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
    return this->type;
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
game::simulation::DrawRecord *game::simulation::CStone::StepAndDraw()
{
    if (health == 0)
        return nullptr;
    return DrawImage(0x10, 0, health);
}

CC_THISCALL game::simulation::DrawRecord *S4R_CStone_StepAndDraw(game::simulation::CStone *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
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
        CDecoObjects::Instance().RemoveObject((int)id);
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
void game::simulation::CStone::Dump(io::stream::TextWriter &os)
{
    this->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
}

void CC_THISCALL S4R_CStone_Dump(game::simulation::CStone *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x412760 (thiscall, four stack arguments: the source, the id, x, y; ret 0x10; returns this): the constructor from a deco object.
   The interface constructor 0x40D770 runs first on the source (its record), then the vptr, the job word at +0x26 (GfxObjectFirstJob,
   0x586030, of the type at +0x0C) and the health byte copied from the source. Nothing after the interface constructor can throw
   (GfxObjectFirstJob is a lookup), so the rebuild has no unwind guard here. */
game::simulation::CStone::CStone(const CDecoObject *source, int id, int x, int y)
    : IDecoObject(reinterpret_cast<const uint8_t *>(source), id, x, y)
{
    this->graphicsJob = (uint16_t)S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), (int)type); /* 0x586030 */
    health = source->health;
}

game::simulation::CStone *CC_THISCALL S4R_CStone_Construct(game::simulation::CStone *self, const game::simulation::CDecoObject *source, int id, int x, int y)
{
    game::simulation::CStone *result = ::new (static_cast<void *>(self)) game::simulation::CStone(source, id, x, y);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x10 of this function */
    return result;
}

/* 0x412690 (thiscall, five stack arguments: x, y, word0C, count, id; ret 0x14; returns this): see CStone.hpp. The unwind action of
   the original frame is DestructInterface (0x5B1B70); nothing after the base constructor throws. */
game::simulation::CStone::CStone(int x, int y, int word0C, int count, int id)
    : IDecoObject(x, y, word0C, id, static_cast<uint8_t>(1))
{
    this->graphicsJob = static_cast<uint16_t>(S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), static_cast<int>(type)));
    health = static_cast<uint8_t>(count);
}

game::simulation::CStone *CC_THISCALL S4R_CStone_ConstructPlaced(game::simulation::CStone *self, int x, int y, int word0C, int count, int id)
{
    game::simulation::CStone *result = ::new (static_cast<void *>(self)) game::simulation::CStone(x, y, word0C, count, id);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x14 of this function */
    return result;
}

/* 0x412840 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CDecoObject::InterfaceLoad (0x40D910)
   runs first; its unwind action is DestructInterface (0x40D800), run when a throw passes the rest of the body. Then the vptr and the
   version (must be 1; else the invalid-map exception). */
game::simulation::CStone::CStone(io::stream::TextReader &stream)
    : IDecoObject(stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
}

game::simulation::CStone *CC_THISCALL S4R_CStone_ConstructForLoad(game::simulation::CStone *self, void *stream)
{
    game::simulation::CStone *result = ::new (static_cast<void *>(self)) game::simulation::CStone(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
