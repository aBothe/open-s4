/* game/CCart.hpp - the cart (RTTI CCart, vtable 0x5C9B78). The base is ObjectBase (a guess from the vtable: the damage is an
   override of the object's slot 8). The byte at +0xD4 chooses the damage path: when it is set, the cart takes the damage
   directly (ObjectBase::SubHealth); otherwise the cart's own predicate, release and notify run (not rebuilt yet). */
#ifndef S4R_CCART_HPP
#define S4R_CCART_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

namespace game::simulation {

class CCart : public ObjectBase {
public:
    /* the byte of the cart that selects the damage path (+0xD4; not a named field yet) */
    static constexpr unsigned kDirectDamageByte = 0xD4;

    /* 0x461220 (thiscall, one argument: the amount; ret 4). Virtual slot 8 of CCart. */
    void TakeDamage(int amount);
};

}

/* the hook entry (thiscall; ret 4) */
void CC_THISCALL S4R_CCart_TakeDamage(game::simulation::CCart *self, int amount);

#endif
