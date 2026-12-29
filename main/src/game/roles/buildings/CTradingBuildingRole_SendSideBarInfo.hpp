/* game/roles/buildings/CTradingBuildingRole_SendSideBarInfo.hpp - the hook thunk of CTradingBuildingRole::SendSideBarInfo (0x43D720),
   defined in CTradingBuildingRole_SendSideBarInfo.cpp. */
#ifndef S4R_GAME_ROLES_BUILDINGS_CTRADINGBUILDINGROLE_SENDSIDEBARINFO_HPP
#define S4R_GAME_ROLES_BUILDINGS_CTRADINGBUILDINGROLE_SENDSIDEBARINFO_HPP

#include "msvc6.h"

namespace game::info {
class CInfoExchange;
}

namespace game::roles::buildings {

class CTradingBuildingRole;

/* 0x43D720 (thiscall, two stack arguments: the info record and the flag; ret 8; void): the hook thunk of
   CTradingBuildingRole::SendSideBarInfo */
void CC_THISCALL S4R_CTradingBuildingRole_SendSideBarInfo(CTradingBuildingRole *self, game::info::CInfoExchange *info, uint8_t flag);

}

#endif
