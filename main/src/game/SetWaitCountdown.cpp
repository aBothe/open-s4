/* game/SetWaitCountdown.cpp - the countdown setter 0x55C970 (see SetWaitCountdown.hpp). The globals are the wait dialog's
 * countdown flag and start value; the handler is CGuiEventHandler::Current() (0xA32A30). */
#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "game/SetWaitCountdown.hpp"

namespace {

/* the countdown is active (non-zero picks the countdown from the start tick) (0xA18224) */
inline uint8_t &WaitCountdownActive() { return GAME_VAR(uint8_t, 0x00A18224); }
/* the countdown's start value in seconds (0xA18228) */
inline int32_t &WaitCountdownStart() { return GAME_VAR(int32_t, 0x00A18228); }

} /* namespace */

/* 0x55C970 (cdecl, one stack argument: the countdown in seconds; ret 0). The original reads the handler first, then stores the value,
 * the flag (value != 0) and the flag into +0x52 of the handler (no null check, as in the original). */
void CC_CDECL S4R_SetWaitCountdown(int32_t seconds)
{
    const uint8_t active = seconds != 0 ? 1 : 0;
    WaitCountdownStart() = seconds;
    WaitCountdownActive() = active;
    CGuiEventHandler::Current()->pad52 = active;
}
