/* CTradingBuildingRole_Table180.cpp - CTradingBuildingRole (CTradingBuildingRole.hpp): 0x4414E0 (SumTable180MinusTable1AB). The
   sums over the 43-byte tables of the role (table180 at +0x180, table1AB at +0x1AB) are in CTradingBuildingRole.cpp. */
#include "game/roles/buildings/CTradingBuildingRole.hpp"

namespace game {
namespace roles {
namespace buildings {

/* 0x4414E0 (thiscall, one stack argument that is not read; ret 4; returns eax): the sum of the signed bytes table180[i] - table1AB[i]
   for the 43 indices (the original's loop runs 0x2B times, the bytes are movsx) */
int32_t CTradingBuildingRole::SumTable180MinusTable1AB()
{
    int32_t sum = 0;
    for (int32_t index = 0; index < 0x2B; ++index)
        sum += static_cast<int8_t>(table180[index]) - static_cast<int8_t>(table1AB[index]);
    return sum;
}

}
}
}

/* the hook thunk is in the global namespace; the unused argument keeps the ret 4 of the original */
int32_t CC_THISCALL S4R_CTradingBuildingRole_SumTable180MinusTable1AB(game::roles::buildings::CTradingBuildingRole *self, uint32_t unusedArgument)
{
    (void)unusedArgument;
    int32_t r = self->SumTable180MinusTable1AB();
    S4R_NO_TAIL_JUMP();
    return r;
}
