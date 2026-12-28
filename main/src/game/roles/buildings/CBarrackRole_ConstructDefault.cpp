/* CBarrackRole_ConstructDefault.cpp - CBarrackRole::ConstructDefault (0x41D640): the default constructor of the barrack role.
   Hook: {0x0041D640, {0x51, 0x56, 0x8B, 0xF1, 0xE8}, S4R_CBarrackRole_ConstructDefault}. Header: game/roles/buildings/CBarrackRole.hpp */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/buildings/CBuildingLists.hpp"

namespace game {
namespace roles {
namespace buildings {

/* 0x41D640 (thiscall, no arguments; ret 0; returns this): the default constructor. It calls the base constructor 0x428D10
   (S4R_RoleBaseConstruct428D10), then stores +0x180 from the stack slot that holds the caller's ecx (the saved this): the
   original reads the byte at [esp+7], the top byte of that slot, so the value is the high byte of the object's address.
   Then the id vector is empty, the vptr is 0x5C439C and mode (+0x17C) is 2. */
CBarrackRole *CBarrackRole::ConstructDefault()
{
    S4R_RoleBaseConstruct428D10(this);
    idsAllocatorByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005C439Cu);
    mode = 2;
    return this;
}

}
}
}

/* the hook entry of ConstructDefault (0x41D640: thiscall, no arguments; ret 0; returns this) */
game::roles::buildings::CBarrackRole *CC_THISCALL S4R_CBarrackRole_ConstructDefault(game::roles::buildings::CBarrackRole *self)
{
    game::roles::buildings::CBarrackRole *const result = self->ConstructDefault();
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return result;
}
