/* game/roles/buildings/CTradingBuildingRole_FillSideBarRecord0D.hpp - the hook thunk of CTradingBuildingRole::FillSideBarRecord0D (0x43D5E0).
   The member is declared in CTradingBuildingRole.hpp. */
#pragma once

#include "msvc6.h"

namespace game::info {
class CInfoExchange;
}

namespace game::roles::buildings {
class CTradingBuildingRole;
}

/* 0x43D5E0 (thiscall, two stack arguments: the info record and the flag; ret 8; void) */
void CC_THISCALL S4R_CTradingBuildingRole_FillSideBarRecord0D(game::roles::buildings::CTradingBuildingRole *self, game::info::CInfoExchange *info, uint8_t flag);
