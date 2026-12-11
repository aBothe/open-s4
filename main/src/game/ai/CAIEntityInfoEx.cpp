/* game/ai/CAIEntityInfoEx.cpp - CAIEntityInfoEx: the base body (0x507FF0) and the scalar deleting destructor (0x508000) */
#include "s4.h"
#include "game/ai/CAIEntityInfoEx.hpp"

namespace game::ai {

/* 0x507FF0: mov [ecx], 0x5F61FC; ret */
void CAIEntityInfoEx::DtorBody() {
    vtable = VTBL_CAIEntityInfoEx;
}

} /* namespace game::ai */

/* 0x507FF0 */
void CC_THISCALL S4R_CAIEntityInfoEx_DtorBody(game::ai::CAIEntityInfoEx *self) {
    self->DtorBody();
}

/* 0x508000 (slot 0): the vtable is stored, then the object is freed when bit 0 of the flag argument is set; returns this */
game::ai::CAIEntityInfoEx *CC_THISCALL S4R_CAIEntityInfoEx_ScalarDtor(game::ai::CAIEntityInfoEx *self, uint32_t flags) {
    self->DtorBody();
    if (flags & 1)
        game_delete(self);
    return self;
}
