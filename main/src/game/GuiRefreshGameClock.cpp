/* game/GuiRefreshGameClock.cpp - 0x542C40 (see GuiRefreshGameClock.hpp). A free function: the owner is not known. The clock refresh at
   0x5420B0 is an exception-framed function of its own (not rebuilt here); it takes no arguments and is called through its address. */
#include "s4.h"
#include "game/GuiRefreshGameClock.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the flag cleared by the call (byte 0xA161B4; its readers are not known yet) */
uint8_t &ClockFlag() { return GAME_VAR(uint8_t, 0x00A161B4); }

} /* namespace */

/* 0x542C40 (cdecl, no arguments; ret 0): see GuiRefreshGameClock.hpp. The caller at 0x542CAA sets al itself after the call, so the
   eax left by 0x5420B0 is not read. */
void CC_CDECL S4R_RefreshGameClock(void)
{
    ClockFlag() = 0;
    if (resources::CTextManager::Current() != nullptr)
        reinterpret_cast<void (CC_CDECL *)()>(0x005420B0)();
}
