/*
 * game/objects/CDecoObject.cpp - the simple virtual slots of CDecoObject (CDecoObject.hpp): 0x40DB30 (slot 0), 0x40DB00 (slot 6),
 * 0x40DB10 (slot 8), 0x40DB20 (slot 10) and 0x40DAF0 (slot 25).
 */
#include "engine/ExeImage.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "engine/bbsupport/CBBException.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "msvc6_stream.h"
#include "game/objects/CDecoObject.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/BuildOverRule.hpp"

using game::simulation::DecoKind;

using game::simulation::ObjectFlags;

namespace game::simulation {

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

#define DECO_VTBL              ((void *)EXE_ADDRESS(0x005C25A4))   /* CDecoObject */
#define DECO_INTERFACE_VTBL    ((void *)EXE_ADDRESS(0x005C24AC))   /* IDecoObject */
#define DECO_ELEMENT_INNER_VTBL ((void *)EXE_ADDRESS(0x005C2530))  /* the vtable the destructor leaves while it frees the array */
#define DECO_ELEMENT_VTBL      ((void *)EXE_ADDRESS(0x005C2524))   /* the vtable of each 0x18-byte element */

/* 0x40DB40 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor */
CDecoObject *CDecoObject::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

/* 0x40DB60 (thiscall, no arguments; ret 0): sets the vtable, then the interface's destructor */
void CDecoObject::Destruct()
{
    vtbl = DECO_VTBL;
    DestructInterface();
}

/* 0x40D800 (thiscall, no arguments; ret 0): see CDecoObject.hpp */
void CDecoObject::DestructInterface()
{
    vtbl = DECO_INTERFACE_VTBL;
    if (buildOver == BuildOverRule::TooBig) {
        int cell = (int)CellIndex();
        ::game::map::Landscape::Get().ObjectStore()[cell] = 0;
    }
    vtbl = DECO_ELEMENT_INNER_VTBL;
    uint8_t *element = (uint8_t *)(uintptr_t)elementsBegin;
    uint8_t *end = (uint8_t *)(uintptr_t)elementsEnd;
    while (element != end) {
        *(void **)element = DECO_ELEMENT_VTBL;
        element += 0x18;
    }
    game_delete((void *)(uintptr_t)elementsBegin);
    elementsBegin = 0;
    elementsEnd = 0;
    elementsLimit = 0;
    ObjectBase::Destruct();
    S4R_NO_TAIL_JUMP();   /* keeps the base destructor's ret 0 in this function (no tail jump) */
}

/* 0x40D750 (thiscall, one argument: the flags; ret 4): the interface's scalar deleting destructor (slot 2 of 0x5C24AC) */
CDecoObject *CDecoObject::InterfaceScalarDeleting(unsigned flags)
{
    DestructInterface();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x40D9A0 (thiscall, one argument: the stream; ret 4): the interface's save (slot 1 of 0x5C24AC). The base record is written
   by 0x470B10 (the shared save of the object's base part, not rebuilt: its own fields are not known here). */
void CDecoObject::SaveInterface(msvc6::OStream &stream)
{
    S4R_MovingEntity_WriteBase(reinterpret_cast<game::simulation::MovingEntity *>(this), &stream); /* 0x470B10 */

    stream << ' '; stream << (unsigned)(1); stream << ' ';        /* the interface's version (1) */
    stream << ' '; stream << (bool)((uint8_t)buildOver); stream << ' ';   /* +0x44 (buildOver) */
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
void CDecoObject::AdvanceAnimation(bool running)
{
    const uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t delta = now - lastStepTick;
    lastStepTick = now;
    if (delta != 0 && running)
        animationFrame = static_cast<uint8_t>((static_cast<uint32_t>(animationFrame) + delta) % frameCount);
}

game::simulation::DrawRecord *CDecoObject::DrawImage(uint8_t drawKind, uint32_t frame, int direction)
{
    DrawRecord &record = DrawRecord::Instance();
    S4R_GfxGetObjectImage(resources::CGfxManager::Current(), reinterpret_cast<resources::GfxImage *>(&record), graphicsJob, frame,
                          direction); /* 0x5864E0 */
    record.SetKindAndVisibility(drawKind, flags);
    record.selectionMark = game::simulation::SelectionMark::None;
    return &record;
}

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

/* 0x40DA30 (thiscall, six arguments; ret 0x18): the deco object's constructor (the vtable 0x5C25A4). The base constructor
   0x40D640 (kept original, called by address) gets a1 to a4 and 1; then the vtable, the word of a3 (0x586030, the word at
   +0x26), the flags at +0x48 (1) and +0x49 (1 when startStageFlag is zero), the random value 0x5860C0 of that word (the byte at +0x4A;
   its low byte is the divisor), the byte at +0x24 (startFrame modulo the divisor) and the word at +0x4C (the low word of the dword
   at +0x20 of the time object, the global at 0xA32A04). The start frame is read at [esp+0x2C] after the call and the
   startStageFlag argument at [esp+0x30] (the original's stack; its meaning is a guess from the stage it sets); the original's frame unwinds DestructInterface when a call after the base
   constructor throws; the rebuild does not reproduce that (see the note in CDecoObject.hpp). A zero divisor traps in the
   original as well (idiv). */
CDecoObject *CDecoObject::ConstructDeco(int x, int y, int objectType, int id, int startFrame, int startStageFlag)
{
    ConstructBase(x, y, objectType, id, 1);
    vtbl = DECO_VTBL;

    int firstJob = (int)S4R_GfxObjectFirstJob(resources::CGfxManager::Current(), objectType); /* 0x586030 */
    graphicsJob = (uint16_t)firstJob;
    playingForward = 1;
    stage = (startStageFlag == 0) ? 1 : 0;
    int frames = (int)S4R_GfxObjectFrames(resources::CGfxManager::Current(), (unsigned)(uint16_t)firstJob); /* 0x5860C0 */
    frameCount = (uint8_t)frames;
    int divisor = frames & 0xFF;
    animationFrame = (uint8_t)(startFrame % divisor);
    lastTick = (uint16_t)game::CGameClock::Instance().GetTick();
    return this;
}

/* 0x40DA00 (thiscall, one argument: a bool; ret 4): the word at +0x0C looked up in a table (0x40D540 for a nonzero argument,
   0x40D580 otherwise; both are the table's lookups of another subsystem, called by address). When the lookup finds nothing (0),
   the word itself is the result. */
int CDecoObject::LookupWord0C(bool first)
{
    int key = this->type;
    int found = first ? LookupTableKeyFirst(key) : LookupTableKeySecond(key);
    return found != 0 ? found : key;
}

/* 0x40D540 (cdecl, one stack argument: the key; ret 0): the table at 0x6268F0, 8-byte entries (key at +0, value at +4). A zero
   key at the start gives 0; otherwise the scan compares each key with the argument and returns the value of the match, and a
   zero key after an entry ends the scan with 0. */
int CDecoObject::LookupTableKeyFirst(int key)
{
    uint32_t entryKey = TableKeyAt(0);
    if (entryKey == 0)
        return 0;
    for (uint32_t index = 0;; ++index) {
        if (entryKey == static_cast<uint32_t>(key))
            return static_cast<int>(TableValueAt(index));
        entryKey = TableNextKeyAt(index);
        if (entryKey == 0)
            return 0;
    }
}

/* 0x40D580 (cdecl, one stack argument: the value; ret 0): the same table; the scan compares each value (at +4) with the argument
   and returns the key of the match; a zero key after an entry ends the scan with 0. */
int CDecoObject::LookupTableKeySecond(int value)
{
    if (TableKeyAt(0) == 0)
        return 0;
    for (uint32_t index = 0;; ++index) {
        if (TableValueAt(index) == static_cast<uint32_t>(value))
            return static_cast<int>(TableKeyAt(index));
        if (TableNextKeyAt(index) == 0)
            return 0;
    }
}

/* 0x40D640 (thiscall, five arguments: x, y, word0C, the id, the flag; ret 0x14): see the header. The order of the original's stores is
   kept: Construct first, the zeroed fields, the vptr, the kind (+0x0A), the flag bytes, the type, the flags, the position, and the cell
   word last. The interface part is the object of DECO_INTERFACE_VTBL, as in InterfaceConstruct (0x40D770). */
CDecoObject *CDecoObject::ConstructBase(int x, int y, int word0C, int id, uint8_t flag)
{
    Construct(id);
    logicUpdateSlot = -1;
    animationFrame = 0;
    byte25 = 0;
    graphicsJob = 0;
    word28 = 0;
    word2A = 0;
    lastStepTick = 0;
    byte34 = flag;
    elementsBegin = 0;
    elementsEnd = 0;
    elementsLimit = 0;
    buildOver = static_cast<BuildOverRule>(flag);
    vtbl = DECO_INTERFACE_VTBL;
    kind = ObjectKind::DecoObject;
    this->type = static_cast<uint16_t>(word0C);
    this->AddFlag(ObjectFlags::Visible);
    pos = flag != 0 ? game::map::MapPosition(0) : game::map::MapPosition::Pack(x, y);
    ::game::map::Landscape::Get().ObjectStore()[x + y * ::game::map::Landscape::Get().Size()] = static_cast<uint16_t>(id);
    return this;
}

/* 0x40D770 (thiscall, four arguments: the record, the id, x, y; ret 0x10): the interface's constructor. The record's word at
   +0x0C becomes the object's word0C; the position is y << 16 plus x (+0x18); the cell word at x + y * width (0x6829A8) gets
   the id's low word; the id's low byte goes to +0x34. The flag at +0x14 gets bit 8. */
CDecoObject *CDecoObject::InterfaceConstruct(const uint8_t *record, int id, int x, int y)
{
    Construct(id);
    logicUpdateSlot = -1;
    animationFrame = 0;
    byte25 = 0;
    graphicsJob = 0;
    word28 = 0;
    word2A = 0;
    lastStepTick = 0;
    byte34 = (uint8_t)id;
    elementsBegin = 0;
    elementsEnd = 0;
    elementsLimit = 0;
    buildOver = BuildOverRule::TooBig;
    vtbl = DECO_INTERFACE_VTBL;
    kind = ObjectKind::DecoObject;
    this->type = *(const uint16_t *)(record + 0x0C);
    this->AddFlag(ObjectFlags::Visible);
    pos = game::map::MapPosition::Pack(x, y);
    ::game::map::Landscape::Get().ObjectStore()[x + y * game::map::Landscape::Get().Size()] = (uint16_t)id; /* the cells per row (x + y * width) */
    return this;
}

/* the exception of a bad version: an object with only its vtable (0x5C1B88), thrown with the game's _CxxThrowException
   (the same type and throw info as CMapFile's ThrowCBBException, 0x60C650) */
#define DECO_CBB_EXC_VTBL ((const void *)EXE_ADDRESS(0x005C1B88))
static void __attribute__((noinline)) ThrowDecoException()
{
    struct {
        const void *vptr;
    } exc = {DECO_CBB_EXC_VTBL};
    msvc6::CxxThrowException(&exc, engine::bbsupport::CBBException::ThrowInfo());
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* 0x40D910 (thiscall, one argument: the stream; ret 4): the interface's load (vtable 0x5C24AC). The base part is read by 0x4709C0
   (IAnimatedEntity::LoadBase); then the vtable, the version (must be 1) and the bool at +0x44 (buildOver). The
   original's frame has the unwind action 0x40D8B0 (the partial destructor: the element array and the base), run for a
   bad version before the throw; the rebuild calls it the same way. Returns the object. */
CDecoObject *CDecoObject::InterfaceLoad(msvc6::IStream &stream)
{
    reinterpret_cast<game::simulation::IAnimatedEntity *>(this)->LoadBase(&stream);
    vtbl = DECO_INTERFACE_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1) {
        reinterpret_cast<IAnimatedEntity *>(this)->DestructBody();
        ThrowDecoException();
    }
    stream >> (bool *)(&buildOver);
    return this;
}

/* 0x40DB70 (thiscall, one argument: the stream; ret 4): the load (see CDecoObject.hpp). The original's frame has one unwind
   action: after the interface's load, the state is 0, and an exception unwinds through DestructInterface (0x40D800). The
   version check throws in that state, so the rebuild runs DestructInterface before the throw. The frame itself is not
   reproduced (the same as the destructor's). */
void CDecoObject::Load(msvc6::IStream &stream)
{
    InterfaceLoad(stream);
    vtbl = DECO_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1) {
        DestructInterface();
        ThrowDecoException();
    }
    stream >> (bool *)(&playingForward);
    stream >> (bool *)(&stage);
    short frameCountWord = 0;
    stream >> (&frameCountWord);   /* the original reads a short here (operator>>(short&), 0x5C151C) */
    frameCount = (uint8_t)frameCountWord;
    stream >> (&lastTick);
}

/* 0x40DC20 (thiscall, one argument: the stream; ret 4): virtual slot 1, the save of a deco object (see CDecoObject.hpp) */
void CDecoObject::Save(msvc6::OStream &stream)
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
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ScalarDeleting(game::simulation::CDecoObject *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CDecoObject_Destruct(game::simulation::CDecoObject *self) { self->Destruct(); }
void CC_THISCALL S4R_CDecoObject_DestructInterface(game::simulation::CDecoObject *self) { self->DestructInterface(); }
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceScalarDeleting(game::simulation::CDecoObject *self, unsigned flags) { return self->InterfaceScalarDeleting(flags); }
void CC_THISCALL S4R_CDecoObject_SaveInterface(game::simulation::CDecoObject *self, void *stream) { self->SaveInterface(*(msvc6::OStream *)stream); }
void CC_THISCALL S4R_CDecoObject_Save(game::simulation::CDecoObject *self, void *stream) { self->Save(*(msvc6::OStream *)stream); }
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceConstruct(game::simulation::CDecoObject *self, const uint8_t *record, int id, int x, int y)
{
    return self->InterfaceConstruct(record, id, x, y);
}
void CC_THISCALL S4R_CDecoObject_Load(game::simulation::CDecoObject *self, void *stream) { self->Load(*(msvc6::IStream *)stream); }
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceLoad(game::simulation::CDecoObject *self, void *stream) { return self->InterfaceLoad(*(msvc6::IStream *)stream); }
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
    return self->ConstructDeco(x, y, objectType, id, startFrame, startStageFlag);
}

game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ConstructBase(game::simulation::CDecoObject *self, int x, int y, int word0C, int id, int flag)
{
    game::simulation::CDecoObject *result = self->ConstructBase(x, y, word0C, id, static_cast<uint8_t>(flag));
    /* not a tail call: a jump at the end would hide this function's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
