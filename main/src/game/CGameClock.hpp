/* game/CGameClock.hpp - the game clock: the object whose pointer is at 0xA32A04 (see s4.h). Its dword at +0x20 is the current
   game tick (AIMain, AlertSlots and CGameRun read it so). The same global is also read as the game state pointer
   (CStateGame::Current); both names refer to the one global, and only the +0x20 field is used here.
   The global instance is CGameClock::Instance(), a reference to the object the global pointer holds. The object is not
   constructed by the rebuild (it is made by the game), so sizeof is only a lower bound. */
#ifndef S4R_CGAMECLOCK_HPP
#define S4R_CGAMECLOCK_HPP

#include "msvc6.h"

namespace game {

class CGameClock
{
public:
    static inline const uint32_t kGlobalPointer = EXE_ADDRESS(0x00A32A04); /* the global pointer to the clock object */
    static const uint32_t kTickOffset = 0x20;          /* the dword at +0x20 is the current tick */

    /* the pointer stored at 0xA32A04 (kGlobalPointer): the clock object, NULL in the menus. Not made here; the game owns it. */
    static CGameClock *&Current() { return GAME_VAR(CGameClock *, kGlobalPointer); }
    /* the global instance: the object the pointer at kGlobalPointer holds */
    static CGameClock &Instance() { return *Current(); }

    /* the current game tick of the global instance */
    int32_t GetTick() const { return tick; }
    /* stores the current game tick in the global instance (CStateGame_Run writes it for each network tick) */
    void SetTickValue(uint32_t value) { tick = static_cast<int32_t>(value); }

    /* one draw of the shared game random (ScriptRandomRoll, the Lua roll 0x484500, and the time limit step 0x485480):
       count++, seed = seed * 0x6C078965 + 1, returns the high word of the new seed */
    uint32_t DrawRandomHighWord()
    {
        randomCount = randomCount + 1u;
        randomSeed = randomSeed * 0x6C078965u + 1u;
        return randomSeed >> 16;
    }

    /* +0x00..+0x1F: the game object's own fields, not read by the clock */
    uint8_t pad00[kTickOffset];
    /* +0x20: the current game tick */
    int32_t tick;
    /* +0x24..+0x4B: not named here */
    uint8_t pad24[0x4C - 0x24];
    /* +0x4C: the seed of the shared game random (see DrawRandomHighWord) */
    uint32_t randomSeed;
    /* +0x50: the call count of the shared game random */
    uint32_t randomCount;
};

static_assert(offsetof(CGameClock, tick) == CGameClock::kTickOffset, "CGameClock::tick is at +0x20");
static_assert(offsetof(CGameClock, randomSeed) == 0x4C, "CGameClock::randomSeed is at +0x4C");
static_assert(offsetof(CGameClock, randomCount) == 0x50, "CGameClock::randomCount is at +0x50");

} /* namespace game */

#endif
