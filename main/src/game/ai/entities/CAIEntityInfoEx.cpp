/**
 * @file CAIEntityInfoEx.cpp
 * @brief CAIEntityInfoEx (namespace game::ai)
 * @details
 *   CAIEntityInfoEx (CAIEntityInfoEx.hpp), the base of the AI entity infos (vtable 0x5F61FC, one slot): the base body (0x507FF0, stores the vtable, the destructor body of the tower info) and the scalar deleting destructor (0x508000, slot 0). The base has no instance of its own in the binary. Checked: the build and checkrets only.
 */

/* game/ai/CAIEntityInfoEx.cpp - CAIEntityInfoEx: the base body (0x507FF0) and the scalar deleting destructor (0x508000) */
#include "s4.h"
#include "game/ai/entities/CAIEntityInfoEx.hpp"

namespace game::ai::entities {

/* 0x507FF0: mov [ecx], 0x5F61FC; ret */
void CAIEntityInfoEx::DtorBody() {
    vtable = VTBL_CAIEntityInfoEx;
}

} /* namespace game::ai::entities */

/* 0x507FF0 */
void CC_THISCALL S4R_CAIEntityInfoEx_DtorBody(game::ai::entities::CAIEntityInfoEx *self) {
    self->DtorBody();
}

namespace game::ai::entities {

/* 0x508000 (slot 0): the vtable is stored, then the object is freed when bit 0 of the flag argument is set; returns this */
CAIEntityInfoEx *CAIEntityInfoEx::ScalarDtor(uint32_t flags)
{
    this->DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

} /* namespace game::ai::entities */

/* 0x508000: thunk to CAIEntityInfoEx::ScalarDtor */
game::ai::entities::CAIEntityInfoEx * CC_THISCALL S4R_CAIEntityInfoEx_ScalarDtor(game::ai::entities::CAIEntityInfoEx *self, uint32_t flags)
{
    return self->ScalarDtor(flags);
}
