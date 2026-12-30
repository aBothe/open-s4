/* game/objects/CMushroom.hpp - a mushroom of the decorative objects (RTTI CMushroom, vtable 0x5C2910), derived from IDecoObject.
   Rebuilt and hooked: the class word of slot 0 (0x4114A0, ClassWord; the dword at 0x626C64), the scalar deleting destructor
   of slot 2 (0x4114B0, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x411560 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Also rebuilt and hooked: the tick of slot 5 (0x411790, Tick) and the step of slot 8 (0x411900, AdvanceFrames).
   Also rebuilt and hooked: the debug dump of slot 1 (0x411630, Dump). Not rebuilt (still original): the load and the remaining slots. */
#ifndef S4R_CMUSHROOM_HPP
#define S4R_CMUSHROOM_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/SequencedDecoObject.hpp"

namespace game::simulation {

class CMushroom final : public SequencedDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x411630 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x411790 */
    unsigned ApplyHealing(int amount) override;              /* 6: 0x411960 */
    void ApplyDamage(int amount) override;                   /* 8: 0x411900 */
    void TickLogic() override;                               /* 25: 0x411810 */
    /* slot 2 */
    ~CMushroom() override = default;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x4114A0 (thiscall, no arguments; ret 0): virtual slot 0. ClassWordValue(), -1 (0x626C64 of the original; nothing writes it) */
    int ClassWord();
    /* the dword that ClassWord returns (the global at 0x626C64) */
    static int &ClassWordValue() { static int value = -1; return value; }

    /* 0x4114D0 (thiscall, four arguments: the record, the id, x, y; ret 0x10; returns this): the mushroom's constructor. The
       interface's constructor (CDecoObject::InterfaceConstruct), the vtable 0x5C2910, playingForward = 1, stage = 3, animationFrame and frameCount
       from the record (+0x24, +0x4A), the sequence job graphicsJob = GfxObjectFirstJob(word0C) + stage. The original's exception frame that
       only restores the chain is not reproduced. */
    CMushroom(const uint8_t *record, int id, int x, int y);
    /* 0x4113B0 (thiscall, five arguments: x, y, word0C, id, flag; ret 0x14; returns this): the constructor of a new mushroom placed by
       the map. CDecoObject::ConstructBase (0x40D640, flag 0 or 1) runs first; then the vptr, the bool 1 at +0x48, the raw flag byte at +0x49,
       the dword at +0x4C = 0, graphicsJob = the sequence job of word0C plus the flag byte, byte +0x4A = the frame count of graphicsJob. With a zero
       flag byte the object registers with 0x1F and byte +0x24 = 0. Otherwise one step of the shared random (CStateGame +0x4C) sets byte
       +0x24 to (seed >> 16) modulo the frame count and bit 0x02000000 is set. Name is a guess. */
    CMushroom(int x, int y, int word0C, int id, int flag);
    /* 0x411570 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, the mirror of CPlant::ConstructForLoad.
       CDecoObject::InterfaceLoad (0x40D910) runs first; its unwind action is DestructInterface (0x40D800). Then the vptr, the version
       (must be 1; else the invalid-map exception), the bool at +0x48, the shorts at +0x49 and +0x4A and the dword at +0x4C. */
    explicit CMushroom(io::stream::TextReader &stream);
    /* 0x411960 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);
    /* 0x411900 (thiscall, one argument, unused; ret 4; virtual slot 8): one step of the mushroom's sequence. The same
       instructions as CPlant::AdvanceFrames (0x411FF0) with step 1: the flag at +0x49 is counted up, bit 0x02000000 of field14
       is cleared, the counter at +0x24 is zeroed, graphicsJob = the sequence job of word0C plus the flag, frameCount = the object's
       frame count of that word, the dword at +0x4C is zeroed, and the logic update is registered with 0x1F. The name is a guess. */
    void AdvanceFrames(int32_t unused);
    /* 0x411790 (thiscall, no arguments; ret 0; virtual slot 5): the tick. The time dword at +0x2C takes the game tick; a nonzero
       difference moves the counter at +0x24 modulo the period at +0x4A; then the draw record 0x732C98 is filled and returned.
       The name is a guess. */
    DrawRecord *StepAndDraw();
    /* 0x411810 (thiscall, no arguments; ret 0; virtual slot 25): the logic update of a mushroom. The state byte at +0x49 (above 4
       does nothing) selects the case (jump table 0x4118EC). States 0 to 2 count the dword at +0x4C up to 5, then advance the state
       and set graphicsJob to the sequence job plus the new state; state 3 sets the cell marks (0x40FC10) and returns without the
       registration; state 3 reached by the counter zeroes +0x4C; state 4 counts the byte at +0x24 and removes the object (0x40EA10)
       at the frame count. Name is a guess. */
    void LogicUpdate();
    /* 0x411630 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The interface's record (0x40D9A0)
       first, then 1, the bool at +0x48, the bytes at +0x49 and +0x4A, the dword at +0x4C. */
    void Dump(io::stream::TextWriter &os);

    int32_t growthCounter; /* +0x4C: the tick count towards the next stage */
};

static_assert(sizeof(CMushroom) == 0x50, "CMushroom size");
static_assert(offsetof(CMushroom, growthCounter) == 0x4C, "growthCounter");

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CMushroom_ClassWord(game::simulation::CMushroom *self);
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ScalarDeleting(game::simulation::CMushroom *self, unsigned flags);
int32_t CC_THISCALL S4R_CMushroom_ReturnOne(game::simulation::CMushroom *self, int32_t unused);
void CC_THISCALL S4R_CMushroom_Destruct(game::simulation::CMushroom *self);
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_Construct(game::simulation::CMushroom *self, const uint8_t *record, int id, int x, int y); /* 0x4114D0 (ret 0x10) */
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ConstructPlaced(game::simulation::CMushroom *self, int x, int y, int word0C, int id, int flag); /* 0x4113B0 (ret 0x14; returns this) */
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ConstructForLoad(game::simulation::CMushroom *self, void *stream); /* 0x411570 (ret 4; returns this) */
void CC_THISCALL S4R_CMushroom_AdvanceFrames(game::simulation::CMushroom *self, int32_t unused);
game::simulation::DrawRecord *CC_THISCALL S4R_CMushroom_StepAndDraw(game::simulation::CMushroom *self); /* 0x411790 */
void CC_THISCALL S4R_CMushroom_LogicUpdate(game::simulation::CMushroom *self); /* 0x411810 */
void CC_THISCALL S4R_CMushroom_Dump(game::simulation::CMushroom *self, void *stream); /* 0x411630 */

#endif
