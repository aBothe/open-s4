/* game/ai/taskforce/CAITaskForceManakopters.hpp - CAITaskForceManakopters (vtable 0x5F7638): the manakopter task force, derived
   from CAITaskForce. Its vtable slot 8 (0x517E20, AssignKindManakopters) overrides the base's slot 8 (0x50CB00); slot 11 is the
   shared SetCurrent (0x516130). Its slot 10 is 0x517D60, not the derived families' 0x516DD0, so it does not derive from
   CAITaskForceDerived. Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEMANAKOPTERS_HPP
#define S4R_CAITASKFORCEMANAKOPTERS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceManakopters ((const void *)0x005F7638)

class CAITaskForceManakopters : public CAITaskForce {
public:
    /* 0x517E20 (vtable slot 8, thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the same prologue as
       AssignKind (0x517A20): SetObjectFlags, slot 11 with -1, byte35 and byte36 cleared, SetState(1), byte34 cleared. Then the kind
       (0..12, else false) selects: 0 returns true; 1 SetFlag2000, slot 11 with id, byte35 0x6D, byte36 0, SetState(8), true;
       11 byte35 0x6E, byte36 0, SetState(1), true; 12 byte35 0x6E, byte36 0, SetState(0xA), true. */
    uint8_t AssignKindManakopters(uint32_t kind, uint32_t id, uint32_t bits);
};

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceManakopters.cpp) */
uint8_t CC_THISCALL S4R_CAITaskForceManakopters_AssignKind_517E20(game::ai::taskforce::CAITaskForceManakopters *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517E20 (thiscall, ret 0xC) */

#endif
