/* GuiEventProc_Clicks.hpp - the globals of GuiEngine2.dll that the click and tooltip cases of the event procedure
 * (0x188056B0..0x18805EF7, GuiEventProc_Clicks.cpp) use and that GuiEngineGlobals.hpp does not name yet.
 * Image base 0x18800000. Names marked (guess) are not confirmed. The two tooltip flag bytes of the original are the
 * hasSurface fields of the tooltip records (ExtTooltip() + 0x148 = 0x18811D20, PlainTooltip() + 0x148 = 0x18811E78). */
#ifndef S4R_GUI_GUIEVENTPROC_CLICKS_HPP
#define S4R_GUI_GUIEVENTPROC_CLICKS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

/* [0x188115C0]: GetTickCount of the last event (guess: the time of the last click or move) */
inline uint32_t &LastTickCount() { return GAME_VAR(uint32_t, 0x188115C0); }
/* [0x18811E79]: set to 1 by the click case and cleared by the hover case (guess). This is the pad149 byte of the plain
 * tooltip record (PlainTooltip() + 0x149), so the name is only a guess for a byte the record does not name. */
inline uint8_t &PlainTooltipReleased() { return GAME_VAR(uint8_t, 0x18811E79); }
/* [0x1880B0D8]: GetTickCount of the last plain tooltip release (guess: its timer; no offset added) */
inline uint32_t &PlainTooltipTimer() { return GAME_VAR(uint32_t, 0x1880B0D8); }
/* [0x1880B0DC]: GetTickCount + 0x2BC when the ext tooltip was set, 0xFFFFFFFF when it was cleared (guess: its timer) */
inline uint32_t &ExtTooltipTimer() { return GAME_VAR(uint32_t, 0x1880B0DC); }

} /* namespace engine::guiengine */

#endif
