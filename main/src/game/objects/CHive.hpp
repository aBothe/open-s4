/* game/objects/CHive.hpp - a hive of the decorative objects (RTTI CHive, vtable 0x5C27C4), derived from ObjectBase.
   Rebuilt and hooked: the class word of slot 0 (0x410C50, ClassWord; the dword at 0x626C48), the scalar deleting destructor
   of slot 2 (0x410C60, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x410CE0 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Also rebuilt and hooked: the tick of slot 5 (0x410F40, Tick) and the sequence roll of slot 8 (0x4111B0, RollSequence).
   Not rebuilt (still original): the save of slot 1 (0x410DC0) and the remaining slots. */
#ifndef S4R_CHIVE_HPP
#define S4R_CHIVE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CHive : public ObjectBase {
public:
    /* 0x410C50 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626C48 */
    int ClassWord();
    /* 0x410C60 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
       of the flags the object goes back to the deco pool. Returns the object. */
    CHive *ScalarDeleting(unsigned flags);

    /* 0x411260 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);
    /* 0x410CE0 (thiscall, no arguments; ret 0): sets the vtable to CHive's and runs the decorative interface's destructor */
    void Destruct();

    /* 0x410F40 (thiscall, no arguments; ret 0; virtual slot 5): the tick. The time dword at +0x2C takes the game tick; the
       difference moves the counter at +0x24 modulo the period at +0x4A; then the draw record. Returns the record (0x732C98).
       The name is a guess. */
    void *Tick();
    /* 0x4111B0 (thiscall, one argument, unused; ret 4; virtual slot 8): one step of the sequence, driven by a roll of the game's
       random generator. Name is a guess. */
    void RollSequence(int32_t unused);
};

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CHive_ClassWord(game::simulation::CHive *self);
game::simulation::CHive *CC_THISCALL S4R_CHive_ScalarDeleting(game::simulation::CHive *self, unsigned flags);
int32_t CC_THISCALL S4R_CHive_ReturnOne(game::simulation::CHive *self, int32_t unused);
void CC_THISCALL S4R_CHive_Destruct(game::simulation::CHive *self);
void *CC_THISCALL S4R_CHive_Tick(game::simulation::CHive *self); /* 0x410F40 */
void CC_THISCALL S4R_CHive_RollSequence(game::simulation::CHive *self, int32_t unused); /* 0x4111B0 */

#endif
