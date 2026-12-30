/* game/objects/CHive.hpp - a hive of the decorative objects (RTTI CHive, vtable 0x5C27C4), derived from IDecoObject.
   Rebuilt and hooked: the class word of slot 0 (0x410C50, ClassWord; the dword at 0x626C48), the scalar deleting destructor
   of slot 2 (0x410C60, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x410CE0 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Also rebuilt and hooked: the tick of slot 5 (0x410F40, Tick) and the sequence roll of slot 8 (0x4111B0, RollSequence).
   Also rebuilt and hooked: the debug dump of slot 1 (0x410DC0, Dump). Not rebuilt (still original): the remaining slots. */
#ifndef S4R_CHIVE_HPP
#define S4R_CHIVE_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/SequencedDecoObject.hpp"

namespace game::simulation {

class CHive final : public SequencedDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x410DC0 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x410F40 */
    unsigned ApplyHealing(int amount) override;              /* 6: 0x411260 */
    void ApplyDamage(int amount) override;                   /* 8: 0x4111B0 */
    void TickLogic() override;                               /* 25: 0x410FC0 */
    /* slot 2 */
    ~CHive() override = default;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x410C50 (thiscall, no arguments; ret 0): virtual slot 0. SlotZeroWord(), -1 (0x626C48 of the original; nothing writes it) */
    int ClassWord();
    /* the dword at 0x626C48, returned by slot 0 (ClassWord) */
    static int &SlotZeroWord() { static int value = -1; return value; }

    /* 0x411260 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);

    /* 0x410F40 (thiscall, no arguments; ret 0; virtual slot 5): the tick. The time dword at +0x2C takes the game tick; the
       difference moves the counter at +0x24 modulo the period at +0x4A; then the draw record. Returns the record (0x732C98).
       The name is a guess. */
    DrawRecord *StepAndDraw();
    /* 0x4111B0 (thiscall, one argument, unused; ret 4; virtual slot 8): one step of the sequence, driven by a roll of the game's
       random generator. Name is a guess. */
    void RollSequence(int32_t unused);
    /* 0x411270 (thiscall, no arguments; ret 0; bool in al): true when a cell of the ring of 80 offsets (the signed (dx, dy) pairs
       at 0x66E6EC + 4i, i from the start index word at 0x66E5C4) lies inside the map (both coordinates unsigned below the width at
       0x6829A8) and its object (the shared table 0x738A4C by the cell word) is a deco object whose type is an animal type
       (animals::IsAnimalTypeId). The name is a guess. */
    bool HasAnimalNeighbour();
    /* 0x410FC0 (thiscall, no arguments; ret 0; virtual slot 25): the logic update of a hive. The predicate 0x411270 (original) runs
       first: true makes the step 3, false 1. The state byte at +0x49 selects the case (jump table 0x411190); above 5 nothing
       happens. The counter dword at +0x4C grows by the step (states 0 to 2) or by 1 (states 4 and 5); state 3 counts the dword at
       +0x50 down. Every case that does not return ends in the registration with 0x1F. Name is a guess. */
    void LogicUpdate();
    /* 0x410B70 (thiscall, five arguments: x, y, word0C, id, flag; ret 0x14; returns this): the constructor of a new hive. The base
       constructor CDecoObject::ConstructBase (0x40D640) runs first with flag as 0 or 1; its unwind action is DestructInterface. Then the
       vptr, +0x50 = 0x196, the bool 1 at +0x48, the byte flag at +0x49, the dword at +0x4C = 0. The predicate 0x411270 picks the
       sequence job: true adds 1 to +0x49 and uses the job of word0C; false keeps +0x49 and uses the job plus 1. Then graphicsJob, the frame
       count into +0x4A, the registration with 0x1F and byte +0x24 = 0. Name is a guess. */
    CHive(int x, int y, int word0C, int id, int flag);
    /* 0x410CF0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, the mirror of CPlant::ConstructForLoad.
       CDecoObject::InterfaceLoad (0x40D910) runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version
       (must be 1; else the invalid-map exception), the bool at +0x48, the shorts at +0x49 and +0x4A, the dword at +0x4C and the dword
       at +0x50. */
    explicit CHive(io::stream::TextReader &stream);
    /* 0x410C80 (thiscall, four arguments: the source hive and three words passed on to the base constructor 0x40D770; ret 0x10; returns
       this): the copy constructor. The base constructor runs first with the four arguments in their order; then the dword at +0x4C is 0,
       the vptr is 0x5C27C4, the bytes +0x49 and +0x4A, the word +0x26, the dword +0x50 and the byte +0x24 are copied from the source, and
       the bool byte +0x48 is 1. The three words are not named (the base constructor's arguments). */
    CHive(const CHive *source, uint32_t baseArgument2, uint32_t baseArgument3, uint32_t baseArgument4);
    /* 0x410DC0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The interface's record (0x40D9A0,
       CDecoObject::SaveInterface) first, then 1, the bool at +0x48, the bytes at +0x49 and +0x4A, the dwords at +0x4C and +0x50. */
    void Dump(io::stream::TextWriter &os);

    int32_t growthCounter; /* +0x4C: the tick count towards the next stage */
    int32_t countdown; /* +0x50: stage 3 counts it down */
};

static_assert(sizeof(CHive) == 0x54, "CHive size");
static_assert(offsetof(CHive, growthCounter) == 0x4C, "growthCounter");
static_assert(offsetof(CHive, countdown) == 0x50, "countdown");

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CHive_ClassWord(game::simulation::CHive *self);
game::simulation::CHive *CC_THISCALL S4R_CHive_ScalarDeleting(game::simulation::CHive *self, unsigned flags);
int32_t CC_THISCALL S4R_CHive_ReturnOne(game::simulation::CHive *self, int32_t unused);
void CC_THISCALL S4R_CHive_Destruct(game::simulation::CHive *self);
game::simulation::DrawRecord *CC_THISCALL S4R_CHive_StepAndDraw(game::simulation::CHive *self); /* 0x410F40 */
void CC_THISCALL S4R_CHive_RollSequence(game::simulation::CHive *self, int32_t unused); /* 0x4111B0 */
void CC_THISCALL S4R_CHive_LogicUpdate(game::simulation::CHive *self); /* 0x410FC0 */
bool CC_THISCALL S4R_CHive_HasAnimalNeighbour(game::simulation::CHive *self); /* 0x411270 (thiscall, ret 0) */
game::simulation::CHive *CC_THISCALL S4R_CHive_ConstructPlaced(game::simulation::CHive *self, int x, int y, int word0C, int id, int flag); /* 0x410B70 (ret 0x14; returns this) */
game::simulation::CHive *CC_THISCALL S4R_CHive_ConstructForLoad(game::simulation::CHive *self, void *stream); /* 0x410CF0 (ret 4; returns this) */
void CC_THISCALL S4R_CHive_Dump(game::simulation::CHive *self, void *stream); /* 0x410DC0 */
game::simulation::CHive *CC_THISCALL S4R_CHive_ConstructCopy(game::simulation::CHive *self, const game::simulation::CHive *source, uint32_t baseArgument2, uint32_t baseArgument3, uint32_t baseArgument4); /* 0x410C80 (ret 0x10; returns this) */

#endif
