/*
 * game/objects/CDecoObject.cpp - the simple virtual slots of CDecoObject (CDecoObject.hpp): 0x40DB30 (slot 0), 0x40DB00 (slot 6),
 * 0x40DB10 (slot 8), 0x40DB20 (slot 10) and 0x40DAF0 (slot 25).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "resources/CGfxManager.hpp"
#include "game/persistence/EntityLoad.hpp"

using game::simulation::DecoKind;

namespace game::simulation {

int CDecoObject::SaveClassId() { return ClassWord(); }
void CDecoObject::WriteSaveRecord(io::stream::TextWriter &stream) { Save(stream); }
DrawRecord *CDecoObject::UpdateImage() { return StepAndDraw(); }
unsigned CDecoObject::ApplyHealing(int amount) { return static_cast<unsigned>(ReturnOneArg(amount)); }
void CDecoObject::ApplyDamage(int amount) { NoOpArg(amount); }
unsigned CDecoObject::HitPoints() { return static_cast<unsigned>(ReturnOne()); }
void CDecoObject::TickLogic() { LogicUpdate(); }
void CDecoObject::operator delete(void *block) { CDecoObjects::FreeBlock(block); }

/* 0x40DB30 (thiscall, no arguments; ret 0): virtual slot 0 */
int CDecoObject::ClassWord()
{
    return SlotZeroWord();
}

/* 0x40DB00 (thiscall, one argument; ret 4): virtual slot 6 */
int CDecoObject::ReturnOneArg(int unused)
{
    (void)unused;
    return 1;
}

/* 0x40DB10 (thiscall, one argument; ret 4): virtual slot 8 */
void CDecoObject::NoOpArg(int unused)
{
    (void)unused;
}

/* 0x40DB20 (thiscall, no arguments; ret 0): virtual slot 10 */
int CDecoObject::ReturnOne()
{
    return 1;
}

/* 0x40DAF0 (thiscall, no arguments; ret 0): virtual slot 25 */
void CDecoObject::LogicUpdate()
{
}

/* 0x40DD80 (thiscall; ret 0): virtual slot 5 of CDecoObject (the base's slot 5 is a CRT thunk). A tick of the object: the word at
   +0x4C follows the low word of the time (the dword at +0x20 of the time object, the global at 0xA32A04); the difference (delta,
   unsigned) moves the frame byte animationFrame (+0x24) when the frame count (the byte at +0x4A, frameCount, above 1) allows it: with
   stage == 1 and playingForward set, the frame takes (frame + delta) modulo the count and playingForward is cleared when it reaches
   count - 1; with playingForward clear the frame is reduced by delta (0 when delta is larger) and playingForward is set at 0; with
   stage != 1 the frame takes (frame + delta) modulo the count. Then the event 0x5864E0 (of the object 0xA32A1C, with graphicsJob, the frame and 1; the
   first argument is 0x732C98) and the globals 0x732F60 (0x10 for the word at +0x0C 0x7B, else the kind), 0x732CAE (0) and
   0x732F62 (flag: field14 & 0x80100 == 0x100). The original returns the address 0x732C98 in eax (0x40DE68, mov eax, 0x732c98,
   after the event; the last write to eax before the ret), so the rebuild returns it too: a caller may use the result. */
game::simulation::DrawRecord *CDecoObject::StepAndDraw()
{
    uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    uint32_t old = lastTick;
    lastTick = (uint16_t)now;
    uint32_t delta = (uint32_t)(uint16_t)now - old;
    if (delta != 0) {
        uint32_t period = frameCount;
        if (period > 1) {
            if (IsPingPong()) {
                if (playingForward != 0) {
                    uint32_t remainder = ((uint32_t)animationFrame + delta) % period;
                    animationFrame = (uint8_t)remainder;
                    if ((remainder & 0xFF) == period - 1)
                        playingForward = 0;
                } else {
                    if (delta <= animationFrame)
                        animationFrame = (uint8_t)(animationFrame - (uint8_t)delta);
                    else
                        animationFrame = 0;
                    if (animationFrame == 0)
                        playingForward = 1;
                }
            } else {
                animationFrame = (uint8_t)(((uint32_t)animationFrame + delta) % period);
            }
        }
    }
    return DrawImage(this->decoKind == DecoKind::Peg01 ? 0x10 : static_cast<uint8_t>(kind), animationFrame, 1);
}

/* 0x40DA30 */
CDecoObject::CDecoObject(int x, int y, int objectType, int id, int startFrame, int startStageFlag)
    : SequencedDecoObject(x, y, objectType, id, static_cast<uint8_t>(1))
{
    int firstJob = (int)S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), objectType); /* 0x586030 */
    graphicsJob = (uint16_t)firstJob;
    playingForward = 1;
    stage = (startStageFlag == 0) ? 1 : 0;
    int frames = (int)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (unsigned)(uint16_t)firstJob); /* 0x5860C0 */
    frameCount = (uint8_t)frames;
    int divisor = frames & 0xFF;
    /* bug of the original fixed: an object without frames divided by zero */
    animationFrame = (uint8_t)(divisor != 0 ? startFrame % divisor : 0);
    lastTick = (uint16_t)game::CGameClock::Instance().GetTick();
}

/* 0x40DB70. A bad version throws; IDecoObject's destructor (0x40D800, the original's unwind action) then runs. */
CDecoObject::CDecoObject(io::stream::TextReader &stream) : SequencedDecoObject(stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (bool *)(&playingForward);
    stream >> (bool *)(&stage);
    short frameCountWord = 0;
    stream >> (&frameCountWord);   /* the original reads a short here (operator>>(short&), 0x5C151C) */
    frameCount = (uint8_t)frameCountWord;
    stream >> (&lastTick);
}

/* 0x40DC20 (thiscall, one argument: the stream; ret 4): virtual slot 1, the save of a deco object (see CDecoObject.hpp) */
void CDecoObject::Save(io::stream::TextWriter &stream)
{
    SaveInterface(stream);

    stream << ' '; stream << (unsigned)(1); stream << ' ';        /* the object's version (1) */
    stream << ' '; stream << (bool)(playingForward); stream << ' ';   /* +0x48 */
    stream << ' '; stream << (bool)(stage); stream << ' ';   /* +0x49 */
    stream << ' '; stream << (int)(frameCount); stream << ' ';    /* +0x4A: a byte, written as an int (zero extended) */
    stream << ' '; stream << (uint16_t)(lastTick); stream << ' '; /* +0x4C */
}

}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CDecoObject_ClassWord(game::simulation::CDecoObject *self) { return self->ClassWord(); }
int CC_THISCALL S4R_CDecoObject_ReturnOneArg(game::simulation::CDecoObject *self, int unused) { return self->ReturnOneArg(unused); }
void CC_THISCALL S4R_CDecoObject_NoOpArg(game::simulation::CDecoObject *self, int unused) { self->NoOpArg(unused); }
int CC_THISCALL S4R_CDecoObject_ReturnOne(game::simulation::CDecoObject *self) { return self->ReturnOne(); }
void CC_THISCALL S4R_CDecoObject_LogicUpdate(game::simulation::CDecoObject *self) { self->LogicUpdate(); }
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ScalarDeleting(game::simulation::CDecoObject *self, unsigned flags)
{
    self->CDecoObject::~CDecoObject();
    if ((flags & 1) != 0)
        game::simulation::CDecoObject::operator delete(self);
    return self;
}
void CC_THISCALL S4R_CDecoObject_Destruct(game::simulation::CDecoObject *self) { self->CDecoObject::~CDecoObject(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CDecoObject_DestructInterface(game::simulation::CDecoObject *self)
{
    self->IDecoObject::~IDecoObject();
    S4R_NO_TAIL_JUMP();
}
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceScalarDeleting(game::simulation::CDecoObject *self, unsigned flags)
{
    self->IDecoObject::~IDecoObject();
    if ((flags & 1) != 0)
        game_delete(self);
    return self;
}
void CC_THISCALL S4R_CDecoObject_SaveInterface(game::simulation::CDecoObject *self, void *stream) { self->SaveInterface(*(io::stream::TextWriter *)stream); }
void CC_THISCALL S4R_CDecoObject_Save(game::simulation::CDecoObject *self, void *stream) { self->Save(*(io::stream::TextWriter *)stream); }
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceConstruct(game::simulation::CDecoObject *self, const uint8_t *record, int id, int x, int y)
{
    ::new (static_cast<void *>(self)) game::simulation::IDecoObject(record, id, x, y);
    return self;
}
void CC_THISCALL S4R_CDecoObject_Load(game::simulation::CDecoObject *self, void *stream)
{
    ::new (static_cast<void *>(self)) game::simulation::CDecoObject(*(io::stream::TextReader *)stream);
}
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceLoad(game::simulation::CDecoObject *self, void *stream)
{
    ::new (static_cast<void *>(self)) game::simulation::IDecoObject(*(io::stream::TextReader *)stream);
    return self;
}
int CC_THISCALL S4R_CDecoObject_LookupWord0C(game::simulation::CDecoObject *self, int first) { return self->LookupWord0C((uint8_t)first != 0); }

int CC_CDECL S4R_CDecoObject_LookupTableKeyFirst(int key)
{
    const int result = game::simulation::CDecoObject::LookupTableKeyFirst(key);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_CDECL S4R_CDecoObject_LookupTableKeySecond(int value)
{
    const int result = game::simulation::CDecoObject::LookupTableKeySecond(value);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
CC_THISCALL game::simulation::DrawRecord *S4R_CDecoObject_StepAndDraw(game::simulation::CDecoObject *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ConstructDeco(game::simulation::CDecoObject *self, int x, int y, int objectType, int id, int startFrame, int startStageFlag)
{
    return ::new (static_cast<void *>(self)) game::simulation::CDecoObject(x, y, objectType, id, startFrame, startStageFlag);
}

game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ConstructBase(game::simulation::CDecoObject *self, int x, int y, int word0C, int id, int flag)
{
    ::new (static_cast<void *>(self)) game::simulation::IDecoObject(x, y, word0C, id, static_cast<uint8_t>(flag));
    /* not a tail call: a jump at the end would hide this function's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}
