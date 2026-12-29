/* game/MiniMapPaletteState.hpp - MiniMapPaletteState (name is a guess): the variables of the minimap palette, 0x7D1404 to
   0x7D19A0 in the exe, all zero at the start. The layout is the exe's: the ground colour of player slot 8 overruns into the
   kind table (MiniMapPalette::Initialise), and the player colours of CPlayerViewColors lie inside the colour slots. A variable
   of the rebuild now (engine/MovedGlobals.cpp).
   Difference from the original: colour slot 0 overlaps the last bytes of the CTraceRing at 0x7C5408, so there an object
   without a player is drawn in the colour of whatever trace entry lies there; here slot 0 stays zero, as before the ring
   first wraps. */
#ifndef S4R_GAME_MINIMAPPALETTESTATE_HPP
#define S4R_GAME_MINIMAPPALETTESTATE_HPP

#include "msvc6.h"
#include "game/MiniMapColor.hpp"

namespace game {

struct MiniMapPaletteState {
    static MiniMapPaletteState &Instance() { return s_instance; }

    MiniMapColor playerColours[13];   /* 0x7D1404: by colour slot; slot 12 is the other objects */
    uint8_t      unused4A0[0x18];
    uint8_t      staticObjectBytes[8]; /* 0x7D14B8: guard bytes of the C++ library's static objects; not used */
    uint8_t      blueVariable[0x18];  /* 0x7D14C0: the TStaticConfigIntArray "B" of MINIMAP_COLORS; its values at +8 */
    uint8_t      greenVariable[0x18]; /* 0x7D14D8: "G" */
    uint8_t      redVariable[0x18];   /* 0x7D14F0: "R" */
    int32_t      layerSwitches[6];    /* 0x7D1508: one per MiniMapCategory */
    MiniMapColor ground[8];           /* 0x7D1520: by the player slot of the territory */
    int32_t      kinds[132];          /* 0x7D1580: by object kind; its meaning is not known */
    int32_t      categories[132];     /* 0x7D1790: by object kind */

private:
    static MiniMapPaletteState s_instance;
};

inline MiniMapPaletteState MiniMapPaletteState::s_instance{};

static_assert(offsetof(MiniMapPaletteState, playerColours) == 0x0, "MiniMapPaletteState::playerColours");
static_assert(offsetof(MiniMapPaletteState, blueVariable) == 0xBC, "MiniMapPaletteState::blueVariable");
static_assert(offsetof(MiniMapPaletteState, greenVariable) == 0xD4, "MiniMapPaletteState::greenVariable");
static_assert(offsetof(MiniMapPaletteState, redVariable) == 0xEC, "MiniMapPaletteState::redVariable");
static_assert(offsetof(MiniMapPaletteState, layerSwitches) == 0x104, "MiniMapPaletteState::layerSwitches");
static_assert(offsetof(MiniMapPaletteState, ground) == 0x11C, "MiniMapPaletteState::ground");
static_assert(offsetof(MiniMapPaletteState, kinds) == 0x17C, "MiniMapPaletteState::kinds");
static_assert(offsetof(MiniMapPaletteState, categories) == 0x38C, "MiniMapPaletteState::categories");
static_assert(sizeof(MiniMapPaletteState) == 0x59C, "MiniMapPaletteState");

} // namespace game

#endif
