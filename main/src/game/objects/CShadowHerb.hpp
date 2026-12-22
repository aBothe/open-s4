/* game/objects/CShadowHerb.hpp - a shadow herb of the decorative objects (RTTI CShadowHerb, vtable 0x5C2BA8), derived from ObjectBase.
   Rebuilt and hooked: the class word of slot 0 (0x4121B0, ClassWord; the dword at 0x626CA0), the scalar deleting destructor
   of slot 2 (0x4121C0, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x4121E0 (Destruct: the vtable store, then the decorative interface's destructor 0x40D800).
   Also rebuilt and hooked: the tick of slot 5 (0x412410, Tick).
   Not rebuilt (still original): the save of slot 1 (0x4122B0) and the remaining slots (0x4125E0, 0x4125F0, ...). */
#ifndef S4R_CSHADOWHERB_HPP
#define S4R_CSHADOWHERB_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CShadowHerb : public ObjectBase {
public:
    /* 0x4121B0 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626CA0 */
    int ClassWord();
    /* 0x4121C0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
       of the flags the object goes back to the deco pool. Returns the object. */
    CShadowHerb *ScalarDeleting(unsigned flags);

    /* 0x4125F0 (thiscall, one argument; ret 4; virtual slot 6): returns the constant 1 */
    int32_t ReturnOne(int32_t unused);

    /* 0x412600 (thiscall, one argument, unused; ret 4; virtual slot 28): returns the word at +0x0C (the decorative object's word, see CDecoObject::LookupWord0C), zero-extended */
    uint16_t ReturnWord0C(int32_t unused);

    /* 0x4125E0 (thiscall, one argument, unused; ret 4; virtual slot 8): a no-op. The name is a guess. */
    void NoOpSlot8(int32_t unused);
    /* 0x4121E0 (thiscall, no arguments; ret 0): sets the vtable to CShadowHerb's and runs the decorative interface's destructor */
    void Destruct();
    /* 0x412410 (thiscall, no arguments; ret 0; virtual slot 5): the tick. As CHive::Tick (0x410F40), but the counter at +0x24 only
       moves while the flag byte at +0x49 is neither 1 nor 2. The name is a guess. */
    void *Tick();
};

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CShadowHerb_ClassWord(game::simulation::CShadowHerb *self);
game::simulation::CShadowHerb *CC_THISCALL S4R_CShadowHerb_ScalarDeleting(game::simulation::CShadowHerb *self, unsigned flags);
int32_t CC_THISCALL S4R_CShadowHerb_ReturnOne(game::simulation::CShadowHerb *self, int32_t unused);
int32_t CC_THISCALL S4R_CShadowHerb_ReturnWord0C(game::simulation::CShadowHerb *self, int32_t unused);
void CC_THISCALL S4R_CShadowHerb_Destruct(game::simulation::CShadowHerb *self);
void CC_THISCALL S4R_CShadowHerb_NoOpSlot8(game::simulation::CShadowHerb *self, int32_t unused); /* 0x4125E0 */
void *CC_THISCALL S4R_CShadowHerb_Tick(game::simulation::CShadowHerb *self); /* 0x412410 */

#endif
