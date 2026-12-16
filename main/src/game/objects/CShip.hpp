/* game/objects/CShip.hpp - the ship base of the map (vtable 0x5CA4E4; the transport and the ferry ship derive from it, and it from CVehicle).
   Its step 0x467600 is the shared ship step: two flags of the game (bytes 0x794C02 and 0x794BCC) run the helper 0x470E50 (not
   rebuilt) first; the helper 0x46A020 (not rebuilt) runs next. A ship with a non-zero byte at +0x65 runs its virtual slot 46 (vtable
   +0xB8, not named yet); otherwise the sprite of the ship is drawn through the graphics object at 0xA32A1C (resources::CGfxManager, the
   rebuilt GfxGetImage30) and the globals 0x732F60..0x732F65, 0x732CAE, 0x732CAC and 0x732CF4 are set from the ship's fields.
   The step returns 0x732C98. The layout of the ship's own fields is not decoded; the offsets are named by their use in the step. */
#ifndef S4R_CSHIP_HPP
#define S4R_CSHIP_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CShip : public CVehicle {
public:
    /* 0x467600 (thiscall, no arguments; ret 0): the shared ship step, virtual slot of CShip 0x5CA4E4 (not known; called by the
       ship's own slot 5). Returns 0x732C98. */
    void *Step();
};

}

/* the hook entry (thiscall; ret 0) */
void *CC_THISCALL S4R_CShip_Step(game::simulation::CShip *self);

#endif
