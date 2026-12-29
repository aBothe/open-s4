/* game/EventSettlerSend.hpp - the event that carries a settler value to the event engine (EventSettlerSend.cpp). */
#ifndef S4R_GAME_EVENTSETTLERSEND_HPP
#define S4R_GAME_EVENTSETTLERSEND_HPP

#include "msvc6.h"

namespace game {

/* 0x53D5F0 (cdecl, one argument, plain ret, no results in the port: every caller overwrites eax after the call). Stores
   argument + 0xA15884 in 0xA1587C and sends the event 0x47 with that value as wParam through the event engine (0xA32A10). */
void CC_CDECL S4R_SendSettlerEvent47(uint32_t value);

/* 0xA1587C: the last value sent with the event 0x47 */
inline uint32_t &LastSettlerValue() { static uint32_t value; return value; }

}

#endif
