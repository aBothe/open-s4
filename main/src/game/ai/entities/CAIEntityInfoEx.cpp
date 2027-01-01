/**
 * @file CAIEntityInfoEx.cpp
 * @brief CAIEntityInfoEx (namespace game::ai::entities)
 * @details
 *   CAIEntityInfoEx (CAIEntityInfoEx.hpp), the base of the AI entity infos: the scalar deleting destructor (0x508000, slot 0).
 *   The original base body 0x507FF0 (it stored the vtable) is no longer needed: the compiler stores the vtable pointer.
 *   Checked: the build and checkrets only.
 */

/* game/ai/CAIEntityInfoEx.cpp - CAIEntityInfoEx: the scalar deleting destructor (0x508000) */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/entities/CAIEntityInfoEx.hpp"

namespace game::ai::entities {

/* 0x508000 (slot 0): the object is freed when bit 0 of the flag argument is set; returns this */
CAIEntityInfoEx *CAIEntityInfoEx::ScalarDtor(uint32_t flags)
{
    if (flags & 1)
        game_delete(this);
    return this;
}

} /* namespace game::ai::entities */

/* 0x508000: thunk to CAIEntityInfoEx::ScalarDtor */
game::ai::entities::CAIEntityInfoEx * CC_THISCALL S4R_CAIEntityInfoEx_ScalarDtor(game::ai::entities::CAIEntityInfoEx *self, uint32_t flags)
{
    game::ai::entities::CAIEntityInfoEx *result = self->ScalarDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
