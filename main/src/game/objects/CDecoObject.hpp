/* game/objects/CDecoObject.hpp - a deco object of the shared object table (kind ObjectKind::DecoObject, the byte at +0x0A is 0x20).
   RTTI CDecoObject (vtable 0x5C25A4), derived from ObjectBase; its vtable slots 3 to 24 are the base's (slot 5 is CDecoObject's
   own, 0x40DD80, see below). Rebuilt and hooked: the interface (vtable 0x5C24AC) save (0x40D9A0) and its scalar deleting
   destructor (0x40D750), the object's save (slot 1, 0x40DC20), the object's load (0x40DB70) and the interface's load (0x40D910),
   the interface's constructor (0x40D770, InterfaceConstruct), the deco pool's alloc and free (0x40DCD0 and 0x40DD40,
   CDecoObjects.cpp), the word lookup 0x40DA00 (LookupWord0C; its table helpers 0x40D540 and 0x40D580 are kept original),
   the tick of slot 5 (0x40DD80, Tick; it calls the event 0x5864E0 and the object 0xA32A1C by address), the constructor 0x40DA30
   (ConstructDeco; the EH unwinding frame of the original is not reproduced; its helpers 0x586030 and 0x5860C0 are rebuilt and
   verified, the base constructor 0x40D640 is called by address). Nothing else of the class is original. The class name and the
   slot names are guesses from what the functions do. */
#ifndef S4R_CDECOOBJECT_HPP
#define S4R_CDECOOBJECT_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "game/objects/BuildOverRule.hpp"

namespace game::simulation {

class CDecoObject : public ObjectBase {
public:
    /* 0x40DB30 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626AD0 */
    int ClassWord();
    /* the dword at 0x626AD0, returned by slot 0 (ClassWord); its meaning is not known */
    static int &SlotZeroWord() { return ::game::persistence::PersistentClassIds::decoObject; }
    /* the lookup table at 0x6268F0 of 8-byte entries (LookupTableKeyFirst and LookupTableKeySecond): the key at +0, the value at
       +4, and the key of the next entry at +8 (its names are guesses from the two lookups) */
    static uint32_t &TableKeyAt(uint32_t index) { return GAME_VAR(uint32_t, 0x006268F0u + 8 * index); }
    static uint32_t &TableValueAt(uint32_t index) { return GAME_VAR(uint32_t, 0x006268F4u + 8 * index); }
    static uint32_t &TableNextKeyAt(uint32_t index) { return GAME_VAR(uint32_t, 0x006268F8u + 8 * index); }
    /* 0x40DB00 (thiscall, one argument; ret 4): virtual slot 6. Always 1 */
    int ReturnOneArg(int unused);
    /* 0x40DB10 (thiscall, one argument; ret 4): virtual slot 8. Nothing */
    void NoOpArg(int unused);
    /* 0x40DB20 (thiscall, no arguments; ret 0): virtual slot 10. Always 1 */
    int ReturnOne();
    /* 0x40DAF0 (thiscall, no arguments; ret 0): virtual slot 25. Nothing */
    void LogicUpdate();

        /* 0x40DB40 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
       of the flags the object goes back to the deco pool (CDecoObjects::FreeBlock). Returns the object. */
    CDecoObject *ScalarDeleting(unsigned flags);
    /* 0x40DB60 (thiscall, no arguments): sets the vtable to CDecoObject's and runs DestructInterface */
    void Destruct();
    /* 0x40D800 (thiscall, no arguments): the interface's destructor body. The vtable is the interface's, then (when buildOver is TooBig) the cell word of this object's cell in the table at 0x6829A4 is cleared; the element array at +0x38
       to +0x40 is freed, and the object base's destructor runs last. */
    void DestructInterface();
    /* 0x40D750 (thiscall, one argument: the flags; ret 4): the interface's virtual slot 2 (0x5C24AC), its scalar deleting
       destructor: DestructInterface, then with bit 0 the object is freed with game_delete (not to the deco pool). Returns the object. */
    CDecoObject *InterfaceScalarDeleting(unsigned flags);
    /* 0x40D9A0 (thiscall, one argument: the stream; ret 4): the interface's virtual slot 1 (0x5C24AC), the interface part of the
       save: the record of 0x470B10 (the object's base part), then the version 1 and the buildOver bool. */
    void SaveInterface(msvc6::OStream &stream);
    /* 0x40DC20 (thiscall, one argument: the stream; ret 4): virtual slot 1, the save of a deco object: SaveInterface, then the
       version 1, playingForward, stage (bools), frameCount (an int) and lastTick (an unsigned short). Each field is a space, the value, a space. */
    void Save(msvc6::OStream &stream);
    /* 0x40DB70 (thiscall, one argument: the stream; ret 4): the load of a deco object (the reverse of Save). The interface's
       load 0x40D910 (not rebuilt, called by address) reads the base part; then the version (must be 1; else the object is
       destructed and the CBBException thrown) and playingForward, stage, frameCount and lastTick. */
    void Load(msvc6::IStream &stream);
    /* 0x40D910 (thiscall, one argument: the stream; ret 4): the interface's load (vtable 0x5C24AC): the base part (IAnimatedEntity::LoadBase,
       0x4709C0), the version 1 and the buildOver bool. Returns the object. */
    CDecoObject *InterfaceLoad(msvc6::IStream &stream);
    /* 0x40DA00 (thiscall, one argument: a bool; ret 4): the word at +0x0C looked up in the table at 0x6268F0 (0x40D540 for a
       nonzero argument, else 0x40D580, both kept original); the word itself when the lookup finds nothing. */
    int LookupWord0C(bool first);
    /* 0x40D540 (cdecl, one stack argument: the key; ret 0): the table at 0x6268F0 holds 8-byte entries (key, value); a zero key
       ends it. The value of the first entry whose key is the argument; 0 when there is none. */
    static int CC_CDECL LookupTableKeyFirst(int key);
    /* 0x40D580 (cdecl, one stack argument: the value; ret 0): the same table; the key of the first entry whose value is the
       argument; 0 when there is none. */
    static int CC_CDECL LookupTableKeySecond(int value);
    /* 0x40DD80 (thiscall; ret 0): virtual slot 5 of CDecoObject (CDecoObject's own; the base's slot 5 is a CRT thunk). The tick
       of the object: the time difference of the word at +0x4C moves the counter at +0x24 by the period at +0x4A and the flags
       at +0x48 and +0x49, then the event 0x5864E0 and the globals 0x732F60, 0x732CAE and 0x732F62 are set. Returns 0x732C98 in
       eax (0x40DE68), so the result is a pointer. Names are guesses. */
    /* 0x40DD80 (virtual slot 5): the step of the animation by the elapsed ticks, then the image. The name of the frame fields
       (animationFrame, frameCount, playingForward) is a guess from the walk in StepAndDraw */
    DrawRecord *StepAndDraw();
    /* the steps that the slot 5 of the other still objects (hive, mushroom, plant, shadow herb, tree, stone) shares with it:
       the frame advances by the ticks since the last step, unless the object holds it; then the image of graphicsJob goes to
       the draw record with its kind, no selection mark and the visibility */
    void AdvanceAnimation(bool running);
    DrawRecord *DrawImage(uint8_t drawKind, uint32_t frame, int direction);
    /* 0x40DA30 (thiscall, six arguments; ret 0x18): the constructor of a deco object (vtable 0x5C25A4). The base constructor
       0x40D640 is called by address. The rebuild does not reproduce the original's EH unwinding frame (it would call
       DestructInterface, 0x40D800, when a call after the base constructor throws). Returns the object. */
    CDecoObject *ConstructDeco(int x, int y, int objectType, int id, int startFrame, int startStageFlag);

    /* 0x40D640 (thiscall, five arguments: x, y, word0C, the id, the flag; ret 0x14): the base constructor of ConstructDeco (the interface
       part, vtable 0x5C24AC). ObjectBase::Construct(id) first; then the fields +0x25, +0x26, +0x28, +0x2A, +0x2C, +0x38, +0x3C and
       +0x40 become 0, +0x24 0 and the vptr is set; +0x34 and the buildOver byte (+0x44) get the flag's low byte; the type (+0x0C) gets
       word0C's low word; the flags get bit 8 (Visible); the position is (y << 16) + x, or 0 when the flag is not 0; the cell word at
       x + y * width (0x6829A8) gets the id's low word. Returns this. Its EH frame is not reproduced. */
    CDecoObject *ConstructBase(int x, int y, int word0C, int id, uint8_t flag);

    /* 0x40D770 (thiscall, four arguments: the record, the id, x, y; ret 0x10): the interface's constructor (vtable 0x5C24AC):
       Construct(id), the deco fields, the position (y in the high word, x in the low word) and the cell word of (x, y). Returns the object. */
    CDecoObject *InterfaceConstruct(const uint8_t *record, int id, int x, int y);

    uint8_t  animationFrame;  /* +0x24: the frame of the image; AdvanceAnimation and StepAndDraw move it modulo frameCount (zeroed by the interface's constructor) */
    uint8_t  byte25;     /* +0x25: zeroed by the interface's constructor */
    uint16_t graphicsJob;     /* +0x26: the first job of the object's type (ConstructDeco); DrawImage passes it to the image lookup 0x5864E0 */
    uint16_t word28;     /* +0x28: zeroed by the interface's constructor */
    uint16_t word2A;     /* +0x2A: zeroed by the interface's constructor */
    uint32_t lastStepTick;    /* +0x2C: the tick of the last AdvanceAnimation (zeroed by the interface's constructor) */
    int      logicUpdateSlot;    /* +0x30: -1 when constructed (the object manager's answer, see ObjectBase::RegisterForLogicUpdate) */
    uint8_t  byte34;     /* +0x34: the low byte of the id given to the constructor */
    uint8_t  pad35[0x38 - 0x35];
    uint32_t elementsBegin;   /* +0x38: the element array (0x18 bytes each, vtable 0x5C2524), freed by DestructInterface */
    uint32_t elementsEnd;     /* +0x3C */
    uint32_t elementsLimit;   /* +0x40 */
    uint8_t  pad44[0x44 - 0x44];
    BuildOverRule buildOver; /* +0x44: see BuildOverRule */
    uint8_t  pad45[0x48 - 0x45];
    uint8_t  playingForward;  /* +0x48: a bool the load (0x40DB70) reads; StepAndDraw clears it at the top of the ping-pong and sets it at the bottom */
    uint8_t  stage;          /* +0x49: the growth stage of trees, plants, mushrooms, herbs and hives; on a plain deco object the value 1 selects the ping-pong walk (IsPingPong) */
    bool IsPingPong() const { return stage == 1; }
    uint8_t  frameCount;      /* +0x4A: the frame count of the job (the low byte of S4R_GfxObjectFrames); the modulo of the frame walk */
    uint8_t  byte4B;     /* +0x4B: a byte the debug dump writes between frameCount and lastTick (CPlant.cpp) */
    uint16_t lastTick;        /* +0x4C: the low word of the tick of the last StepAndDraw (the load 0x40DB70 reads it) */
};

static_assert(offsetof(CDecoObject, animationFrame) == 0x24, "animationFrame");
static_assert(offsetof(CDecoObject, graphicsJob) == 0x26, "graphicsJob");
static_assert(offsetof(CDecoObject, word28) == 0x28, "word28");
static_assert(offsetof(CDecoObject, word2A) == 0x2A, "word2A");
static_assert(offsetof(CDecoObject, lastStepTick) == 0x2C, "lastStepTick");
static_assert(offsetof(CDecoObject, logicUpdateSlot) == 0x30, "logicUpdateSlot");
static_assert(offsetof(CDecoObject, byte34) == 0x34, "byte34");
static_assert(offsetof(CDecoObject, elementsBegin) == 0x38, "elementsBegin");
static_assert(offsetof(CDecoObject, elementsEnd) == 0x3C, "elementsEnd");
static_assert(offsetof(CDecoObject, elementsLimit) == 0x40, "elementsLimit");
static_assert(offsetof(CDecoObject, buildOver) == 0x44, "buildOver");
static_assert(offsetof(CDecoObject, playingForward) == 0x48, "playingForward");
static_assert(offsetof(CDecoObject, stage) == 0x49, "stage");
static_assert(offsetof(CDecoObject, frameCount) == 0x4A, "frameCount");
static_assert(offsetof(CDecoObject, byte4B) == 0x4B, "byte4B");
static_assert(offsetof(CDecoObject, lastTick) == 0x4C, "lastTick");

}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CDecoObject_ClassWord(game::simulation::CDecoObject *self);
int CC_THISCALL S4R_CDecoObject_ReturnOneArg(game::simulation::CDecoObject *self, int unused);
void CC_THISCALL S4R_CDecoObject_NoOpArg(game::simulation::CDecoObject *self, int unused);
int CC_THISCALL S4R_CDecoObject_ReturnOne(game::simulation::CDecoObject *self);
void CC_THISCALL S4R_CDecoObject_LogicUpdate(game::simulation::CDecoObject *self);
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ScalarDeleting(game::simulation::CDecoObject *self, unsigned flags);
void CC_THISCALL S4R_CDecoObject_Destruct(game::simulation::CDecoObject *self);
void CC_THISCALL S4R_CDecoObject_DestructInterface(game::simulation::CDecoObject *self);
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceScalarDeleting(game::simulation::CDecoObject *self, unsigned flags);
void CC_THISCALL S4R_CDecoObject_SaveInterface(game::simulation::CDecoObject *self, void *stream);
void CC_THISCALL S4R_CDecoObject_Save(game::simulation::CDecoObject *self, void *stream);
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceConstruct(game::simulation::CDecoObject *self, const uint8_t *record, int id, int x, int y);
void CC_THISCALL S4R_CDecoObject_Load(game::simulation::CDecoObject *self, void *stream);
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_InterfaceLoad(game::simulation::CDecoObject *self, void *stream);
int CC_THISCALL S4R_CDecoObject_LookupWord0C(game::simulation::CDecoObject *self, int first);
int CC_CDECL S4R_CDecoObject_LookupTableKeyFirst(int key);     /* 0x40D540 */
int CC_CDECL S4R_CDecoObject_LookupTableKeySecond(int value);  /* 0x40D580 */
game::simulation::DrawRecord *CC_THISCALL S4R_CDecoObject_StepAndDraw(game::simulation::CDecoObject *self);
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ConstructDeco(game::simulation::CDecoObject *self, int x, int y, int objectType, int id, int startFrame, int startStageFlag);
game::simulation::CDecoObject *CC_THISCALL S4R_CDecoObject_ConstructBase(game::simulation::CDecoObject *self, int x, int y, int word0C, int id, int flag); /* 0x40D640 (ret 0x14) */

#endif
