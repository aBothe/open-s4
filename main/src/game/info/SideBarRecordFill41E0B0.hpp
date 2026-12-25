/* game/info/SideBarRecordFill41E0B0.hpp - the side bar logic command of 0x41E0B0 (reached through the forwarder 0x4268D0, see
   game/objects/ObjectSubobjectForward.hpp). The role's fields are not named here; the .cpp has the overlay. */
#ifndef S4R_GAME_INFO_SIDEBARRECORDFILL41E0B0_HPP
#define S4R_GAME_INFO_SIDEBARRECORDFILL41E0B0_HPP

#include "msvc6.h"

namespace game::info {

/* the forwarder 0x4268D0 (cdecl, a, b, id): the sub-object of CObjectList[id] (+0x58) is the self of the command with (a, b) */
uint32_t SideBarRecordFill41E0B0ForId(uint32_t a, uint32_t b, uint32_t id);

} /* namespace game::info */

/* 0x41E0B0 (thiscall: self in ecx; two stack arguments: the side bar record and the flag byte; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_SideBarRecordFill_41E0B0(void *self, void *record, uint8_t flag);

#endif
