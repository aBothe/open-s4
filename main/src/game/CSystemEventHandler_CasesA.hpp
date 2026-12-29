/* game/CSystemEventHandler_CasesA.hpp - five cases of the event switch of CSystemEventHandler (0x4E9F30, slot 0), see
 * CSystemEventHandler.hpp. The cases 0x02, 0x0D, 0x14, 0x6C and 0x76 are in CSystemEventHandler_CasesA.cpp. */
#ifndef S4R_CSYSTEMEVENTHANDLER_CASESA_HPP
#define S4R_CSYSTEMEVENTHANDLER_CASESA_HPP

#include <stdint.h>
#include "engine/IEventEngine.hpp"

namespace game {
namespace system_event {

/* Returned by a case that the original leaves for the default block 0x4EA51C (the switch's listener forward). Every other
 * return value is the eax the original's case returns directly: 0 or 1. */
constexpr int32_t kJumpToDefaultBlock = -1;

/* Each case takes the event the switch was called with (a plain cdecl call from the switch, which owns the frame). */

/* 0x4EA54F (event 0x02, a case of the switch): returns 1 while the Fullscreen setting is set. Otherwise it moves the graphics
 * window to the client origin of the event's window (ClientToScreen, then SetWindowPosition when the graphics engine exists)
 * and goes to the default block. */
int32_t Case02(const engine::CEvn_Event *event);

/* 0x4EA022 (event 0x0D, a case of the switch): wParam must be 0x3F, else the default block. Opens the manual (GetManualPath,
 * ShowHtml with an empty parameter string) and returns 1. */
int32_t Case0D(const engine::CEvn_Event *event);

/* 0x4E9F72 (event 0x14, a case of the switch): wParam must be 0x2C, else the default block. lParam bit 2 toggles the
 * screenshot request flag and returns 1. Otherwise it takes a JPEG screenshot with an empty name and returns 0. */
int32_t Case14(const engine::CEvn_Event *event);

/* 0x4E9F92 (event 0x76, a case of the switch): no check; returns 1. */
int32_t Case76(const engine::CEvn_Event *event);

/* 0x4EA543 (event 0x6C, a case of the switch): sets the quit request flag and returns 1. */
int32_t Case6C(const engine::CEvn_Event *event);

} // namespace system_event
} // namespace game

#endif
