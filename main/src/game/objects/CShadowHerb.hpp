/* game/objects/CShadowHerb.hpp - a shadow herb of the decorative objects (RTTI CShadowHerb, vtable 0x5C2BA8), derived from IDecoObject.
   Rebuilt and hooked: the class word of slot 0 (0x4121B0, ClassWord; the dword at 0x626CA0), the scalar deleting destructor
   of slot 2 (0x4121C0, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x4121E0 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Also rebuilt and hooked: the tick of slot 5 (0x412410, Tick).
   Also rebuilt and hooked: the debug dump of slot 1 (0x4122B0, Dump).
   Also rebuilt (not yet tested in game): the placed constructor 0x412100 (ConstructPlaced).
   Not rebuilt (still original): the remaining slots (0x4125E0, 0x4125F0, ...). */
#ifndef S4R_CSHADOWHERB_HPP
#define S4R_CSHADOWHERB_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/SequencedDecoObject.hpp"

namespace io::stream { class TextReader; }

namespace game::simulation {

class CShadowHerb final : public SequencedDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x4122B0 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x412410 */
    unsigned ApplyHealing(int amount) override;              /* 6: 0x4125F0 */
    void ApplyDamage(int amount) override;                   /* 8: 0x4125E0 */
    int32_t EntitySlot28(int32_t value) override;            /* 28: 0x412600 */
    void TickLogic() override;                               /* 25: 0x4124A0 */
    /* slot 2 */
    ~CShadowHerb() override = default;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x4121B0 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626CA0 */
    int ClassWord();
    /* the dword that ClassWord returns (the global at 0x626CA0) */
    static int &ClassWordValue() { return ::game::persistence::PersistentClassIds::shadowHerb; }

    /* 0x4125F0 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);

    /* 0x412600 (thiscall, one argument, unused; ret 4; virtual slot 28): returns the word at +0x0C (the decorative object's word, see CDecoObject::LookupWord0C), zero-extended */
    uint16_t ReturnWord0C(int32_t unused);

    /* 0x4125E0 (thiscall, one argument, unused; ret 4; virtual slot 8): a no-op. The name is a guess. */
    void NoOpSlot8(int32_t unused);
    /* 0x412410 (thiscall, no arguments; ret 0; virtual slot 5): the step and draw. As CHive::StepAndDraw (0x410F40), but the counter at +0x24 only
       moves while the flag byte at +0x49 is neither 1 nor 2. The name is a guess. */
    DrawRecord *StepAndDraw();
    /* 0x4124A0 (thiscall, no arguments; ret 0; virtual slot 25): the logic update of a shadow herb. The state byte at +0x49 selects
       the case (jump table 0x4125C8); states above 3 do nothing. State 0 sets the state to 1, the sequence frame and the frame
       count, then registers with 1. State 1 counts the byte at +0x24 up to the frame count; then the state is 2 and the goal finder
       (the global at 0x64F0C0, virtual slot 3) gets (x, y, 1); the counter goes back by one and the registration is 0x1F. State 2
       sets the frame and the frame count, calls the finder the same way and registers with the frame count. State 3 removes the
       object (0x40EA10). Name is a guess. */
    void LogicUpdate();
    /* 0x4122B0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The interface's record (0x40D9A0)
       first, then 1, the bool at +0x48, the bytes at +0x49 and +0x4A, the dword at +0x4C. */
    void Dump(io::stream::TextWriter &os);
    /* 0x4121F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CDecoObject::InterfaceLoad (0x40D910)
       runs first; its unwind action is DestructInterface (0x40D800), run when a throw passes the rest of the body. Then the vptr,
       the version (must be 1; else the invalid-map exception), the bool at +0x48, the bytes at +0x49 and +0x4A (read as shorts)
       and the dword at +0x4C. */
    explicit CShadowHerb(io::stream::TextReader &stream);
    /* 0x412100 (thiscall, five stack arguments: x, y, word0C, id, unused; ret 0x14; returns this): the placed constructor. The base
       constructor gets the flag 0; the fifth argument is not read. The job word at +0x26, playingForward 1, stage 0, the frame count byte
       at +0x4A and the dword at +0x4C = 0; then it registers with the frame count as task. */
    CShadowHerb(int x, int y, int word0C, int id, int unused);

    int32_t growthCounter; /* +0x4C: zeroed by the constructor and read by the load and the dump */
};

static_assert(sizeof(CShadowHerb) == 0x50, "CShadowHerb size");
static_assert(offsetof(CShadowHerb, growthCounter) == 0x4C, "growthCounter");

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CShadowHerb_ClassWord(game::simulation::CShadowHerb *self);
game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ScalarDeleting(game::simulation::CShadowHerb *self, unsigned flags);
int32_t CC_THISCALL S4R_CShadowHerb_ReturnOne(game::simulation::CShadowHerb *self, int32_t unused);
int32_t CC_THISCALL S4R_CShadowHerb_ReturnWord0C(game::simulation::CShadowHerb *self, int32_t unused);
void CC_THISCALL S4R_CShadowHerb_Destruct(game::simulation::CShadowHerb *self);
void CC_THISCALL S4R_CShadowHerb_NoOpSlot8(game::simulation::CShadowHerb *self, int32_t unused); /* 0x4125E0 */
game::simulation::DrawRecord *CC_THISCALL S4R_CShadowHerb_StepAndDraw(game::simulation::CShadowHerb *self); /* 0x412410 */
void CC_THISCALL S4R_CShadowHerb_LogicUpdate(game::simulation::CShadowHerb *self); /* 0x4124A0 */
void CC_THISCALL S4R_CShadowHerb_Dump(game::simulation::CShadowHerb *self, void *stream); /* 0x4122B0 */
game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ConstructForLoad(game::simulation::CShadowHerb *self, void *stream); /* 0x4121F0 (ret 4; returns this) */
game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ConstructPlaced(game::simulation::CShadowHerb *self, int x, int y, int word0C, int id, int unused); /* 0x412100 (ret 0x14; returns this) */

#endif
