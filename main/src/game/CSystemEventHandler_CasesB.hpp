/* game/CSystemEventHandler_CasesB.hpp - the case bodies of the event switch of CSystemEventHandler (0x4E9F30), part B.
 * The switch is in CSystemEventHandler_OnEvent.cpp. The bodies are in
 * CSystemEventHandler_CasesB.cpp. Each one returns the eax the switch returns to its caller. */
#ifndef S4R_CSYSTEMEVENTHANDLER_CASESB_HPP
#define S4R_CSYSTEMEVENTHANDLER_CASESB_HPP

#include <stdint.h>

namespace game {
namespace system_event {

/* 0x4EA51C (the forward; no calling convention, a case body of the switch; returns eax): the event goes to the listener's
 * vtable slot 2 (thiscall, one argument: the event). Without a listener the result is 0. Other cases jump here. */
uint32_t CaseDefault(const uint8_t *event);
/* 0x4EA506 (the case of event type 0; returns eax): a message whose wParam (low word) is 0x9C49 reloads the configuration
 * files (LoadConfigFiles 0x4EBF70, cdecl, no arguments), then the event is forwarded as CaseDefault does. */
uint32_t CaseZero(const uint8_t *event);
/* 0x4EA58C (event 0x19; returns 1): CStateGame::Begin, then the command line's "netgame" value is compared with "???";
 * when they differ the flag at 0x7B8D58 is cleared and the game settings are saved. */
uint32_t Case19(const uint8_t *event);
/* 0x4EA6F8 (event 0x16; returns 1): the window activation. wParam 0 hides the main window in fullscreen; otherwise the GUI
 * engine is resized to -1, -1, -1, -1. */
uint32_t Case16(const uint8_t *event);
/* 0x4EA758 (event 0x03; returns the forward's eax, or 0 without a listener): in windowed mode a message with the window's
 * rectangle goes to the event engine; the render environment is rebuilt from it, then the listener gets the event. */
uint32_t Case03(const uint8_t *event);
/* 0x4EA8CC (event 0x11; returns 1): SetGuiGfxMode(-1), then the GUI engine is resized to the window's origin and its
 * rectangle (the right and bottom edges). */
uint32_t Case11(const uint8_t *event);
/* 0x4EA947 (event 0x04; returns 1): PostQuitMessage(0). */
uint32_t Case04(const uint8_t *event);

} // namespace system_event
} // namespace game

#endif
