/* game/ai/taskforce/CAITaskForceManakopters.cpp - CAITaskForceManakopters (see CAITaskForceManakopters.hpp). */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceManakopters.hpp"

namespace game::ai::taskforce {

/* 0x517E20 (vtable slot 8, thiscall, three stack arguments, ret 0xC; returns a bool): the manakopter kind assignment. */
uint8_t CAITaskForceManakopters::AssignKindManakopters(uint32_t kind, uint32_t id, uint32_t bits) {
    SetObjectFlags(kind, id, bits);
    using SlotFn = void(CC_THISCALL *)(void *, int32_t);
    reinterpret_cast<SlotFn>(VFUNC(this, 11))(this, -1);
    byte35 = 0;
    byte36 = 0;
    SetState(1);
    byte34 = 0;
    if (kind > 12) {
        return 0;
    }
    switch (kind) {
    case 0:
        return 1;
    case 1:
        SetFlag2000();
        reinterpret_cast<SlotFn>(VFUNC(this, 11))(this, static_cast<int32_t>(id));
        byte35 = 0x6D;
        byte36 = 0;
        SetState(8);
        return 1;
    case 11:
        byte35 = 0x6E;
        byte36 = 0;
        SetState(1);
        return 1;
    case 12:
        byte35 = 0x6E;
        byte36 = 0;
        SetState(0xA);
        return 1;
    default:
        return 0;
    }
}

} /* namespace game::ai::taskforce */

uint8_t CC_THISCALL S4R_CAITaskForceManakopters_AssignKind_517E20(game::ai::taskforce::CAITaskForceManakopters *self, uint32_t kind, uint32_t id, uint32_t bits) {
    uint8_t r = self->AssignKindManakopters(kind, id, bits);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
