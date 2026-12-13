/* game/CCart.hpp - the cart (RTTI CCart, vtable 0x5C9B78). The base is ObjectBase (a guess from the vtable: the damage is an
   override of the object's slot 8). The byte at +0xD4 chooses the damage path: when it is set, the cart takes the damage
   directly (ObjectBase::SubHealth); otherwise the cart's own predicate, release and notify run (not rebuilt yet).

   The garrison: the cart is allocated with 0x140 bytes (0x46C135, the constructor 0x45F860 sets the fields +0xB0 to +0xDC
   and +0x128 to +0x13D). Its garrison slots are a msvc6::Vector of 0x10-byte CGarrisonSlot records at +0xB0 and its plans a
   Vector of 0x14-byte CGarrisonPlan records at +0xC0 (see game/garrison/). ReleaseGarrison (0x462140) empties the slots. */
#ifndef S4R_CCART_HPP
#define S4R_CCART_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"
#include "game/garrison/CGarrisonSlot.hpp"
#include "game/garrison/CGarrisonPlan.hpp"

namespace game::simulation {

class CCart : public ObjectBase {
public:
    /* the byte of the cart that selects the damage path (+0xD4; not a named field yet) */
    static constexpr unsigned kDirectDamageByte = 0xD4;

    /* 0x461220 (thiscall, one argument: the amount; ret 4). Virtual slot 8 of CCart. */
    void TakeDamage(int amount);

    /* 0x462140 (thiscall, no arguments; ret 0): the cart's garrison is released. For each garrison slot (re-read after every
       call): an entity of the slot gets tasks through its vtable slot 20 (0x50); a slot with a flag gets two tasks at the position
       one hex step from the cart (types 0x19 and 0x11 / sub 0xD); a slot without a flag gets one task of type 9 with the cart's
       id, and when the entity's word0C is 1 it is pushed to its eco sector (slot 1) or, without a sector, its id is released.
       Then the slot list is emptied. The name is a guess from the behaviour; the callers are 0x460B49 and 0x461603. */
    void ReleaseGarrison();

    /* 0x4625E0 (thiscall, no arguments; ret 0; returns true): each garrison plan with a flag and a count places its goods around the
       cart's position (CPileManager::DepositNear, in chunks of up to eight; the count is zeroed after); then the plan list is
       emptied and the flag bits 0x30000 of field14 are cleared. Called from 0x460B42 (in 0x460AF1) and 0x46160A (in 0x461600). */
    bool DepositGarrisonPlans();

    /* the fields, by the original's offsets; the ObjectBase part is inherited (size 0x24) */
    uint8_t  pad24[0x44 - 0x24];
    uint8_t  heading;          /* +0x44: a signed hex direction (as IFlyingEntity::heading); the step index is (heading + 3) % 6 */
    uint8_t  pad45[0xB0 - 0x45];
    game::garrison::CGarrisonSlotList garrisonSlots; /* +0xB0: the slots (alloc byte, first +0xB4, last +0xB8, end +0xBC) */
    game::garrison::CGarrisonPlanList garrisonPlans; /* +0xC0: the plans (first +0xC4, last +0xC8, end +0xCC) */
};

static_assert(offsetof(CCart, heading) == 0x44, "heading");
static_assert(offsetof(CCart, garrisonSlots) == 0xB0, "garrisonSlots");
static_assert(offsetof(CCart, garrisonPlans) == 0xC0, "garrisonPlans");

}

/* the hook entries (thiscall; ret 4 and ret 0) */
void CC_THISCALL S4R_CCart_TakeDamage(game::simulation::CCart *self, int amount);
void CC_THISCALL S4R_CCart_ReleaseGarrison(game::simulation::CCart *self);
bool CC_THISCALL S4R_CCart_DepositGarrisonPlans(game::simulation::CCart *self);

#endif
