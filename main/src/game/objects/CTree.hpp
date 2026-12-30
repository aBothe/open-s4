/* game/objects/CTree.hpp - a tree of the decorative objects (RTTI CTree, vtable 0x5C2E44), derived from IDecoObject.
   Rebuilt and hooked: the class word of slot 0 (0x412C30, ClassWord), the destructor helper 0x412C60 (Destruct: the vtable
   is set, then the decorative interface's destructor 0x40D800 (CDecoObject::DestructInterface) runs) and the scalar deleting
   destructor of slot 2 (0x412C40, ScalarDeleting; the pool free is the same code as CDecoObject's, 0x412EE0 = 0x40DD40).
   Also rebuilt and hooked: the tick of slot 5 (0x412F20, Tick), the stage step of slot 8 (0x4131A0, AdvanceStage) and the
   forwarding slot 9 (0x413220, ForwardStep).
   Also rebuilt (not yet tested in game): the constructor 0x412C70 (Construct, from a source deco object).
   Also rebuilt (not yet tested in game): the placed constructor 0x412B40 (ConstructPlaced).
   Not rebuilt (still original): the load 0x412D00 (EH frame and stream operators),
   the other slots (0x413230, ...). The debug dump of slot 1 (0x412DC0, Dump) is rebuilt. The class
   has the same member layout as CDecoObject (the interface part at +0x38 to +0x4C), so Destruct reuses CDecoObject's
   destructor on this object by a cast. The class word 0x626CE0 is read from the game global. */
#ifndef S4R_CTREE_HPP
#define S4R_CTREE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/SequencedDecoObject.hpp"

namespace io::stream { class TextReader; }

namespace game::simulation {

class CDecoObject;

class CTree final : public SequencedDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x412DC0 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x412F20 */
    unsigned ApplyHealing(int amount) override;              /* 6: 0x413230 */
    void ApplyDamage(int amount) override;                   /* 8: 0x4131A0 */
    void EntitySlot9(int value) override;                    /* 9: 0x413220 */
    unsigned EntitySlot15() override;                        /* 15: 0x413280 */
    int32_t EntitySlot28(int32_t value) override;            /* 28: 0x413240 */
    void TickLogic() override;                               /* 25: 0x412FB0 */
    /* slot 2 */
    ~CTree() override = default;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x412C30 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626CE0 (the meaning is not known) */
    int ClassWord();
    /* the dword at 0x626CE0, returned by slot 0 (ClassWord) */
    static int &SlotZeroWord() { return ::game::persistence::PersistentClassIds::tree; }

    /* 0x413230 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);

    /* 0x413280 (thiscall, no arguments; ret 0; virtual slot 15): returns the constant 22 */
    int32_t ReturnTwentyTwo();

    /* 0x413240 (thiscall, one argument: the flag, its low byte; ret 4; virtual slot 28). The lookup CDecoObject::LookupWord0C
       (0x40DA00, the flag as a bool) gives r; w is the word at +0x0C. Returns r when r == w; r when buildOver (+0x44) is
       nonzero; w when the byte stage (+0x49) is 1; else 0. The name is a guess. */
    int32_t ResolveWord0C(int32_t flag);
    /* 0x412C70 (thiscall, four arguments: the source deco object, the new id, x, y; ret 0x10): the constructor of a tree. The interface
       constructor (0x40D770) takes the source as its record; then the vtable, the graphicsJob (the job of word0C plus stage = 3, from
       0x586030), the bytes frameCount and animationFrame copied from the source, playingForward = 1 and lastTick = 0. Unlike the plant, no flag bit and
       no byte4B are set. Returns this.  */
    CTree(const CDecoObject *source, int id, int x, int y);
    /* 0x4131A0 (thiscall, one argument, not read; ret 4; virtual slot 8): the tree's per-step update. When stage is 3 the
       terrain byte of the object's cell (CellIndex, the terrain pointer at 0x681E0C) is cleared. Then stage counts up, animationFrame
       is zeroed, graphicsJob becomes the sequence job of word0C plus stage, frameCount the object-frames result of that frame; at stage 4
       the object registers for the logic update with frameCount - 1, at stage 9 with task 0x1F. The name is a guess. */
    void AdvanceStage(int32_t unused);
    /* 0x413220 (thiscall, one argument, unused; ret 4; virtual slot 9): calls the object's virtual slot 8 (AdvanceStage through
       the vtable) with the argument 1. Its eax after that call is the callee's leftover (slot 8 is void); not reproduced. */
    void ForwardStep(int32_t unused);
    /* 0x412F20 (thiscall, no arguments; ret 0; virtual slot 5): the step and draw. As CHive::StepAndDraw (0x410F40), but the counter at +0x24 only
       moves while stage is not 10. The kind byte of the draw record is the object's kind when stage is 3, else 0x10.
       Returns the draw record's address. The name is a guess. */
    DrawRecord *StepAndDraw();
    /* 0x412FB0 (thiscall, no arguments; ret 0; virtual slot 25): the logic update of a tree. The state byte at +0x49 selects the case
       (index table 0x413194, targets 0x413180): states 0 to 2 count the dword at +0x4C up to 0x28, then advance the state and set
       graphicsJob to the sequence job plus the new state; state 3 is then the cell: the level byte of the cell gets 0x71 and the cell
       marks are set (0x40FC10), no registration. State 4 advances, and when the fog test (the object at 0x66063C, virtual slot 8,
       with x and y) holds, plays the sound 0x60 at the position (0x4F35F0). States 9 and 10 count up to 2 (state 10 removes the
       object (0x40EA10) when the byte at +0x24 exceeds the frame count less one). Other states do nothing. Name is a guess. */
    void LogicUpdate();
    /* 0x412DC0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The interface's record (0x40D9A0)
       first, then 1, the bool at +0x48, the bytes at +0x49 and +0x4A, the dword at +0x4C. */
    void Dump(io::stream::TextWriter &os);
    /* 0x412D00 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CDecoObject::InterfaceLoad (0x40D910)
       runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version (must be 1; else the invalid-map
       exception), the bool at +0x48, the bytes at +0x49 and +0x4A (read as shorts) and the dword at +0x4C. */
    explicit CTree(io::stream::TextReader &stream);
    /* 0x412B40 (thiscall, five stack arguments: x, y, word0C, id, flag; ret 0x14; returns this): the constructor of a tree placed on
       the map. The base constructor gets the flag as 0 or 1; the raw flag byte is stored at +0x49. The graphicsJob is the job of word0C plus
       the flag byte, frameCount its frame count, and the dword at +0x4C is zeroed. No flag bit and no byte4B are set. When the buildOver
       byte is zero the object registers with task 0x1F; otherwise animationFrame takes a random value modulo frameCount. */
    CTree(int x, int y, int word0C, int id, int flag);

    int32_t growthCounter; /* +0x4C: the tick count towards the next stage */
};

static_assert(sizeof(CTree) == 0x50, "CTree size");
static_assert(offsetof(CTree, growthCounter) == 0x4C, "growthCounter");

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CTree_ClassWord(game::simulation::CTree *self);
game::simulation::CTree *CC_THISCALL S4R_CTree_ScalarDeleting(game::simulation::CTree *self, unsigned flags);
int32_t CC_THISCALL S4R_CTree_ReturnOne(game::simulation::CTree *self, int32_t unused);
int32_t CC_THISCALL S4R_CTree_ReturnTwentyTwo(game::simulation::CTree *self);
int32_t CC_THISCALL S4R_CTree_ResolveWord0C(game::simulation::CTree *self, int32_t flag); /* 0x413240 */
void CC_THISCALL S4R_CTree_Destruct(game::simulation::CTree *self);
game::simulation::CTree *CC_THISCALL S4R_CTree_Construct(game::simulation::CTree *self, const game::simulation::CDecoObject *source, int id, int x, int y); /* 0x412C70 */
void CC_THISCALL S4R_CTree_AdvanceStage(game::simulation::CTree *self, int32_t unused); /* 0x4131A0 */
void CC_THISCALL S4R_CTree_ForwardStep(game::simulation::CTree *self, int32_t unused); /* 0x413220 */
game::simulation::DrawRecord *CC_THISCALL S4R_CTree_StepAndDraw(game::simulation::CTree *self); /* 0x412F20 */
void CC_THISCALL S4R_CTree_LogicUpdate(game::simulation::CTree *self); /* 0x412FB0 */
void CC_THISCALL S4R_CTree_Dump(game::simulation::CTree *self, void *stream); /* 0x412DC0 */
game::simulation::CTree *CC_THISCALL S4R_CTree_ConstructForLoad(game::simulation::CTree *self, void *stream); /* 0x412D00 (ret 4; returns this) */
game::simulation::CTree *CC_THISCALL S4R_CTree_ConstructPlaced(game::simulation::CTree *self, int x, int y, int word0C, int id, int flag); /* 0x412B40 (ret 0x14; returns this) */

#endif
