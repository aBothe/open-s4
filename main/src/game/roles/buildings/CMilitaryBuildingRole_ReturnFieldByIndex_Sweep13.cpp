/* game/roles/buildings/CMilitaryBuildingRole_ReturnFieldByIndex_Sweep13.cpp - 0x433260 (sweep 13).
 *
 * 0x433260 (thiscall, one argument: the index; ret 4; eax result): compares the index with 2 (case 0x43327C: the byte at +0x181,
 * zero-extended) and with 3 (tail into 0x433271, ReturnField180), else eax = 0. */
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"

namespace game::roles::buildings {

/* 0x433260 (thiscall, one argument: the index; ret 4; eax result) */
uint32_t CMilitaryBuildingRole::ReturnFieldByIndex(int32_t index)
{
    if (index == 2) {
        return class2Capacity;
    }
    if (index == 3) {
        return ReturnField180(index);
    }
    return 0;
}

}  // namespace game::roles::buildings

uint32_t CC_THISCALL S4R_CMilitaryBuildingRole_ReturnFieldByIndex(game::roles::buildings::CMilitaryBuildingRole *self, int32_t index)
{
    const uint32_t result = self->ReturnFieldByIndex(index);
    S4R_NO_TAIL_JUMP();
    return result;
}
