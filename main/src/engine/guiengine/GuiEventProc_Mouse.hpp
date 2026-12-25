/* GuiEventProc_Mouse.hpp - the globals of the mouse cases of the GUI event procedure (0x18804B60) that GuiEngineGlobals.hpp
 * has no accessor for. Addresses are from the listing of GuiEngine2.dll (image base 0x18800000). Names marked (guess) are
 * not confirmed. */
#ifndef S4R_GUI_GUIEVENTPROC_MOUSE_HPP
#define S4R_GUI_GUIEVENTPROC_MOUSE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

/* [0x188115C0]: GetTickCount of the last owner hit (case 7 writes it, case 21 reads it + 700 ms) (guess) */
inline uint32_t &LastOwnerHitTick() { return GAME_VAR(uint32_t, 0x188115C0); }
/* [0x1880B0D8]: base of the hover delay (case 21 reads it + 400 ms) (guess) */
inline uint32_t &HoverTickBase() { return GAME_VAR(uint32_t, 0x1880B0D8); }
/* [0x1880B0DC]: deadline of the ext tooltip; -1 after it was released (case 21) (guess) */
inline uint32_t &ExtTooltipDeadline() { return GAME_VAR(uint32_t, 0x1880B0DC); }
/* [0x1880B7C0]: GetTickCount when the plain tooltip was shown; hidden 8000 ms later (case 21) (guess) */
inline uint32_t &TooltipShownTick() { return GAME_VAR(uint32_t, 0x1880B7C0); }
/* [0x18811B1C]: deadline of the owner image of CachedControl(3) (case 7 sets it to now + 300 ms) (guess) */
inline uint32_t &OwnerDeadline() { return GAME_VAR(uint32_t, 0x18811B1C); }
/* [0x18811E79]: the plain tooltip was hidden; set when it is released, blocks a new show until the next hover (guess) */
inline uint8_t &PlainTooltipSuppressed() { return GAME_VAR(uint8_t, 0x18811E79); }

} /* namespace engine::guiengine */

#endif
