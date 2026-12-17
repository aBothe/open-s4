/* game/objects/CCatapult.hpp - the catapult base (RTTI CCatapult, primary vtable 0x5C9D58, derived from CVehicle; the mixin
   sub-object at +0xB0 is CCatapultMixin, vtable 0x5C9D40). The target index is the dword at +0xCC (the mixin reads it as
   mixin+0x1C). PARTIAL: only the virtual slots 31, 34 and 57 are rebuilt here; the rest of the class is not. */
#ifndef S4R_CCATAPULT_HPP
#define S4R_CCATAPULT_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CCatapult : public CVehicle {
public:
    /* 0x463DD0 (thiscall, one argument, not read; ret 4). Virtual slot 31 of CCatapult 0x5C9D58: clears the target index at +0xCC. */
    void ClearIndex(uint32_t unusedA);

    /* 0x463DE0 (thiscall, two arguments, not read; ret 8). Virtual slot 34 of CCatapult 0x5C9D58: clears the target index at
       +0xCC. The two arguments are not read. */
    void ClearIndexWithArgs(uint32_t unusedA, uint32_t unusedB);

    /* 0x463800 (thiscall, no arguments; ret 0; returns 4). Virtual slot 57 of CCatapult 0x5C9D58: the constant 4. Slot 33
       (0x463DF0, not rebuilt) reads it through the vtable at +0xE4 and uses the value in its arithmetic. The meaning of the
       constant is not known. */
    int ConstantFour();

    /* 0x463810 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of CCatapult 0x5C9D58, the deleting
       destructor. The base body (0x463830, called in the original) stores the catapult vtable 0x5C9D58 at +0x00 and the mixin
       vtable 0x5C9D40 at +0xB0, then jumps to CVehicle::DestroyBase (0x469250). Then bit 0 of the flags frees the object. */
    CCatapult *DeletingDestructor(uint32_t flags);
};

}

void CC_THISCALL S4R_CCatapult_ClearIndex(game::simulation::CCatapult *self, uint32_t unusedA);
void CC_THISCALL S4R_CCatapult_ClearIndexWithArgs(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB);
int CC_THISCALL S4R_CCatapult_ConstantFour(game::simulation::CCatapult *self);
game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_DeletingDestructor(game::simulation::CCatapult *self, uint32_t flags);

#endif
