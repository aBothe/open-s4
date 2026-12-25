/* game/info/SideBarRecordFill436FF0.hpp - the side bar logic command of 0x436FF0 (the target of the forwarder 0x426910, see
   game/objects/ObjectSubobjectForward.hpp). The role's fields are not named here; the .cpp has the overlay. */
#ifndef S4R_GAME_INFO_SIDEBARRECORDFILL436FF0_HPP
#define S4R_GAME_INFO_SIDEBARRECORDFILL436FF0_HPP

#include "msvc6.h"

/* 0x436FF0 (thiscall: self in ecx; two stack arguments: the side bar record and the flag byte; ret 8; void) */
void CC_THISCALL S4R_SideBarRecordFill_436FF0(void *self, void *record, uint8_t flag);

#endif
