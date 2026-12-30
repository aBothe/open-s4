/* game/objects/CPlant.hpp - a plant of the decorative objects (RTTI CPlant, vtable 0x5C2A5C), derived from IDecoObject.
   Rebuilt and hooked: the class word of slot 0 (0x411AF0, ClassWord; the dword at 0x626C80), the scalar deleting destructor
   of slot 2 (0x411B00, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the
   destructor helper 0x411BC0 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Also rebuilt and hooked: the tick of slot 5 (0x411E20, Tick).
   Also rebuilt and hooked: the debug dump of slot 1 (0x411CA0, Dump).
   Also rebuilt (not yet tested in game): the constructor 0x411B20 (Construct, grown from a source deco object).
   Also rebuilt (not yet tested in game): the placed constructor 0x4119F0 (ConstructPlaced).
   Not rebuilt (still original): the load 0x411BD0 (EH frame, stream operators) and the remaining slots. The layout is the decorative layout of CDecoObject, so the destructor helper
   reuses CDecoObject's body by a cast (the same as CTree). */
#ifndef S4R_CPLANT_HPP
#define S4R_CPLANT_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/SequencedDecoObject.hpp"

namespace io::stream { class TextReader; }

namespace game::simulation {

class CDecoObject;

class CPlant final : public SequencedDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x411CA0 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x411E20 */
    unsigned ApplyHealing(int amount) override;              /* 6: 0x412070 */
    void ApplyDamage(int amount) override;                   /* 8: 0x412060 */
    void EntitySlot9(int value) override;                    /* 9: 0x411FF0 */
    unsigned EntitySlot15() override;                        /* 15: 0x411AE0 */
    void TickLogic() override;                               /* 25: 0x411EA0 */
    /* slot 2 */
    ~CPlant() override = default;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x411AF0 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626C80 */
    int ClassWord();
    /* the dword at 0x626C80, returned by slot 0 (ClassWord) */
    static int &SlotZeroWord() { return ::game::persistence::PersistentClassIds::plant; }

    /* 0x412070 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);

    /* 0x412060 (thiscall, one argument, unused; ret 4; virtual slot 8): a no-op. The name is a guess. */
    void NoOpSlot8(int32_t unused);

    /* 0x411AE0 (thiscall, no arguments; ret 0; virtual slot 15): xor eax, eax; mov al, [ecx+0x4B]: returns the byte at +0x4B of the decorative object (not named in CDecoObject) */
    uint8_t ReturnByte4B();
    /* 0x411B20 (thiscall, four arguments: the source deco object, the new id, x, y; ret 0x10): the constructor of a plant that grows
       out of a source object (CDecoObjects::UpdateCell calls it by address). The interface constructor (0x40D770) takes the source
       as its record; then bit 0x02000000 of the flags, the vtable, stage = 3, graphicsJob = the sequence job of word0C plus 3, and the
       source's frameCount, animationFrame and byte4B; playingForward = 1 and lastTick = 0. Returns this.  */
    CPlant(const CDecoObject *source, int id, int x, int y);
    /* 0x4119F0 (thiscall, six stack arguments: x, y, word0C, id, byte4B, flag; ret 0x18; returns this): the constructor of a plant
       placed on the map. The base constructor gets the flag as 0 or 1. The flag byte is stored at +0x49, byte4B at +0x4B. When the
       buildOver byte is nonzero the bit 0x02000000 is set and animationFrame takes a random value modulo frameCount; when it is zero the object
       registers for the logic update with task 0x1F. */
    CPlant(int x, int y, int word0C, int id, int byte4B, int flag);

    /* 0x411FF0 (thiscall, one argument: the step, a byte; ret 4; void): virtual slot 9. Adds the step to the decorative stage,
       clears bit 0x02000000 of field14 and animationFrame, sets graphicsJob to the sequence job's frame (S4R_GfxObjectFirstJob of word0C) plus stage,
       stores the byte the object-frames call returns at frameCount, zeroes the dword at +0x4C and registers for the logic update
       (bit 0x1F). The name is a guess. */
    void AdvanceFrames(uint8_t step);

    /* 0x411E20 (thiscall, no arguments; ret 0; virtual slot 5): the step and draw. As CHive::StepAndDraw (0x410F40), but the counter at +0x24 only
       moves while the flag byte at +0x49 is below 4. The name is a guess. */
    DrawRecord *StepAndDraw();
    /* 0x411EA0 (thiscall, no arguments; ret 0; virtual slot 25): the logic update of a plant. The state byte at +0x49 selects the
       case (jump table 0x411FD8); state 3 and states above 5 do nothing. States 0 to 2 count the dword at +0x4C up to 0x1E: then
       the state advances, graphicsJob is the sequence job plus the new state; state 3 sets bit 0x02000000, sets the cell marks
       (0x40FC10) and returns. Otherwise, with bit 0x00100000 of the flags, the registration takes the delay (the anchor word of
       0x5D78A8 times 31, plus 127, shifted by 8); without it the registration is 0x1F. States 4 and 5 count up to 0x1E, then remove
       the object (0x40EA10) for the types 0xD1 and 0xD2 and when the byte at +0x24 reaches the frame count. Name is a guess. */
    void LogicUpdate();
    /* 0x411CA0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The interface's record (0x40D9A0)
       first, then 1, the bool at +0x48, the bytes at +0x49, +0x4A and +0x4B, the dword at +0x4C. */
    void Dump(io::stream::TextWriter &os);
    /* 0x411BD0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CDecoObject::InterfaceLoad (0x40D910)
       runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1; else the invalid-map
       exception), the bool at +0x48, the bytes at +0x49, +0x4A and +0x4B (read as shorts) and the dword at +0x4C. */
    explicit CPlant(io::stream::TextReader &stream);

    int32_t growthCounter; /* +0x4C: the tick count towards the next stage */
};

static_assert(sizeof(CPlant) == 0x50, "CPlant size");
static_assert(offsetof(CPlant, growthCounter) == 0x4C, "growthCounter");

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CPlant_ClassWord(game::simulation::CPlant *self);
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ScalarDeleting(game::simulation::CPlant *self, unsigned flags);
int32_t CC_THISCALL S4R_CPlant_ReturnOne(game::simulation::CPlant *self, int32_t unused);
void CC_THISCALL S4R_CPlant_NoOpSlot8(game::simulation::CPlant *self, int32_t unused); /* 0x412060 */
int32_t CC_THISCALL S4R_CPlant_ReturnByte4B(game::simulation::CPlant *self);
void CC_THISCALL S4R_CPlant_Destruct(game::simulation::CPlant *self);
game::simulation::CPlant *CC_THISCALL S4R_CPlant_Construct(game::simulation::CPlant *self, const game::simulation::CDecoObject *source, int id, int x, int y); /* 0x411B20 */
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ConstructPlaced(game::simulation::CPlant *self, int x, int y, int word0C, int id, int byte4B, int flag); /* 0x4119F0 (ret 0x18; returns this) */
void CC_THISCALL S4R_CPlant_AdvanceFrames(game::simulation::CPlant *self, uint8_t step); /* 0x411FF0 */
game::simulation::DrawRecord *CC_THISCALL S4R_CPlant_StepAndDraw(game::simulation::CPlant *self); /* 0x411E20 */
void CC_THISCALL S4R_CPlant_LogicUpdate(game::simulation::CPlant *self); /* 0x411EA0 */
void CC_THISCALL S4R_CPlant_Dump(game::simulation::CPlant *self, void *stream); /* 0x411CA0 */
game::simulation::CPlant *CC_THISCALL S4R_CPlant_ConstructForLoad(game::simulation::CPlant *self, void *stream); /* 0x411BD0 (ret 4; returns this) */

#endif
