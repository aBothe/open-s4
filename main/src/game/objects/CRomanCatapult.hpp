/* game/objects/CRomanCatapult.hpp - CRomanCatapult (RTTI name; its mixin pair is at vtable 0x5C9E44). The Roman kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the Roman kind's
   body is rebuilt here: DtorBody (0x4645B0) is a jump to the CCatapult base body (0x463830), so it forwards the call with the
   same object. The name of the class is the RTTI name; the layout is the CCatapult's. Namespace game::simulation. */
#ifndef S4R_CROMANCATAPULT_HPP
#define S4R_CROMANCATAPULT_HPP

#include "msvc6.h"

namespace game::simulation {

class CRomanCatapult {
public:
    /* 0x4645B0 (thiscall, no arguments; ret 0): the Roman body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
};

}

void CC_THISCALL S4R_CRomanCatapult_DtorBody(game::simulation::CRomanCatapult *self); /* 0x4645B0 (thiscall, ret 0) */

#endif
