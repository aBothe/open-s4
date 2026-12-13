/**
 * @file CCart.cpp
 * @brief CCart
 * @details
 *   `src/game/CCart.cpp` (with `CCart.hpp`)
 *   CCart::TakeDamage (0x461220, virtual slot 8 of 0x5C9B78). The byte at +0xD4 set: ObjectBase::SubHealth (0x4728D0, rebuilt).
 *   Clear: the predicate 0x461870, then 0x460AF0 and 0x461930 (both still original, the boundary), and the flags at +0x14 lose
 *   the bits 0x30000 (`& 0xFFFCFFFF`). The three original calls are the nested helpers of this function, not rebuilt yet.
 */
#include "s4.h"
#include "game/CCart.hpp"

namespace game::simulation {

/* the nested original helpers (thiscall, no arguments) of the cart's damage path; not rebuilt yet */
#define FUN_00461870_CartPredicate ((uint8_t(CC_THISCALL *)(void *))0x00461870)  /* the predicate: true for the release path */
#define FUN_00460AF0_CartRelease   ((void(CC_THISCALL *)(void *))0x00460AF0)     /* the release when the predicate is true */
#define FUN_00461930_CartNotify    ((void(CC_THISCALL *)(void *))0x00461930)     /* the notify after the release */

/* the flag bits of the cleared pair at the cart's +0x14 (field14) */
#define CART_FLAG_CLEAR_MASK 0xFFFCFFFFu

/* 0x461220 (thiscall, one argument: the amount; ret 4). Virtual slot 8. */
void CCart::TakeDamage(int amount)
{
    if (reinterpret_cast<uint8_t *>(this)[kDirectDamageByte]) {
        ObjectBase::SubHealth(amount);
        return;
    }
    if (FUN_00461870_CartPredicate(this)) {
        FUN_00460AF0_CartRelease(this);
        field14 = static_cast<int>(static_cast<uint32_t>(field14) & CART_FLAG_CLEAR_MASK);
        FUN_00461930_CartNotify(this);
    } else {
        field14 = static_cast<int>(static_cast<uint32_t>(field14) & CART_FLAG_CLEAR_MASK);
    }
}

}

CC_THISCALL void S4R_CCart_TakeDamage(game::simulation::CCart *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}
