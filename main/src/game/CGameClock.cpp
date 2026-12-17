/* game/CGameClock.cpp - the game clock accessors (CGameClock.hpp) */
#include "s4.h"
#include "game/CGameClock.hpp"

namespace game {

/* the dword at +0x20 of the object at 0xA32A04 (0x4FAE40 reads it as a dword; 0x5085E0 stores it as g_aiTickValue) */
int32_t CGameClock::Tick()
{
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(kGlobalPointer);
    return *reinterpret_cast<const int32_t *>(object + kTickOffset);
}

/* the dword at +0x20 of the object at 0xA32A04 takes the tick (CStateGame_Run.cpp, the network tick) */
void CGameClock::SetTick(uint32_t tick)
{
    uint8_t *object = *reinterpret_cast<uint8_t *const *>(kGlobalPointer);
    *reinterpret_cast<uint32_t *>(object + kTickOffset) = tick;
}

} /* namespace game */
