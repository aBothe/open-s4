/* game/objects/CDecoObject.hpp - a deco object of the shared object table (kind ObjectKind::DecoObject, the byte at +0x0A is 0x20).
   RTTI CDecoObject (vtable 0x5C25A4), derived from IDecoObject; its vtable slots 3 to 24 are the base's (slot 5 is CDecoObject's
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
#include "game/objects/SequencedDecoObject.hpp"

namespace game::simulation {

class CDecoObject final : public SequencedDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0: 0x40DB30 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x40DC20 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x40DD80 */
    unsigned ApplyHealing(int amount) override;              /* 6: 0x40DB00 */
    void ApplyDamage(int amount) override;                   /* 8: 0x40DB10 */
    unsigned HitPoints() override;                           /* 10: 0x40DB20 */
    void TickLogic() override;                               /* 25: 0x40DAF0 */
    /* slot 2 (0x40DB40, 0x40DB60) */
    ~CDecoObject() override = default;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x40DA30 (thiscall, six arguments; ret 0x18): the constructor of a deco object. The base constructor 0x40D640 first
       (flag 1), then the first job of the object's type, playingForward 1, stage, the frame count, the start frame modulo
       the count and the tick. The start frame is read at [esp+0x2C] after the call and the startStageFlag argument at
       [esp+0x30] (the meaning of the latter is a guess from the stage it sets). A zero divisor traps, as the original. */
    CDecoObject(int x, int y, int objectType, int id, int startFrame, int startStageFlag);
    /* 0x40DB70 (thiscall, one argument: the stream; ret 4): the load: the interface's (IDecoObject), then the version (must
       be 1; else the invalid map exception), playingForward, stage, frameCount and lastTick */
    explicit CDecoObject(io::stream::TextReader &stream);

    int ClassWord();
    static int &SlotZeroWord() { return ::game::persistence::PersistentClassIds::decoObject; }
    int ReturnOneArg(int unused);
    void NoOpArg(int unused);
    int ReturnOne();
    void LogicUpdate();
    /* 0x40DC20: the interface's record, then the version 1, playingForward, stage (bools), frameCount (an int) and lastTick
       (an unsigned short). Each field is a space, the value, a space. */
    void Save(io::stream::TextWriter &stream);
    /* 0x40DD80 (thiscall; ret 0): the tick of the object: the time difference of the word at +0x4C moves the counter at
       +0x24 by the period at +0x4A and the flags at +0x48 and +0x49, then the image (DrawImage). The meaning of the three
       (animationFrame, frameCount, playingForward) is a guess from the walk. */
    DrawRecord *StepAndDraw();

    uint16_t lastTick; /* +0x4C: the low word of the tick of the last StepAndDraw */
    uint8_t pad4E[0x50 - 0x4E];
};

static_assert(sizeof(CDecoObject) == 0x50, "CDecoObject size");
static_assert(offsetof(CDecoObject, lastTick) == 0x4C, "lastTick");

}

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
