/* game/CGameClock.hpp - the game clock: the object whose pointer is at 0xA32A04 (see s4.h). Its dword at +0x20 is the current
   game tick (AIMain, AlertSlots and CGameRun read it so). The same global is also read as the game state pointer
   (CStateGame::Current); both names refer to the one global, and only the +0x20 field is used here. */
#ifndef S4R_CGAMECLOCK_HPP
#define S4R_CGAMECLOCK_HPP

#include "msvc6.h"

namespace game {

/* CGameClock: static accessors of the game clock. No instance is made; the object is the one at 0xA32A04. */
class CGameClock
{
public:
    static const uint32_t kGlobalPointer = 0x00A32A04; /* the global pointer to the clock object */
    static const uint32_t kTickOffset = 0x20;          /* the dword at +0x20 is the current tick */

    /* the current game tick (0x4FAE40 slot 73 of CEcoManager reads it; see CGameClock.cpp) */
    static int32_t Tick();
    /* stores the current game tick (CStateGame_Run writes it for each network tick) */
    static void SetTick(uint32_t tick);
};

} /* namespace game */

#endif /* S4R_CGAMECLOCK_HPP */
