/* game/MiniMapPalette.hpp - the minimap palette: the colours of the players, the other objects and the ground, the layer switches and the
   category of each object kind. Read through the accessor each time.
   Colour slots: a player's colour is the slot of its player index (0 to 11); the slot 12 is the colour of the other objects.
   The ground colour is by the player slot of the territory. */
#ifndef S4R_GAME_MINIMAPPALETTE_HPP
#define S4R_GAME_MINIMAPPALETTE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/MiniMapColor.hpp"
#include "game/MiniMapCategory.hpp"
#include "game/MiniMapPaletteState.hpp"
#include "util/CTraceRing.hpp"

namespace game {

/* the object key used for a settler that has a role (the flags & 0xF test), not an object kind of the table: a key of the category table */
constexpr simulation::ObjectKind kSettlerWithRoleKey = static_cast<simulation::ObjectKind>(0x16);

class MiniMapPalette {
public:
    /* the tables are in MiniMapPaletteState */
    static inline const uint32_t kResultBuffer      = 0x00681E10u; /* the callback's result buffer */
    static constexpr unsigned kOwnSlot           = 9;  /* the own, allied and enemy colours (CPlayerViewColors) and the other objects */
    static constexpr unsigned kAllySlot          = 10;
    static constexpr unsigned kEnemySlot         = 11;

    static MiniMapPalette Get()
    {
        return MiniMapPalette();
    }

    /* 0x4F0A60 (cdecl, no arguments; ret 0): fills the palette tables, copies the own, allied, enemy and other colours, and
       reads each player's colour from the graphics engine into the ground colour of its slot. Called at 0x4C4AEC. */
    static void Initialise();

    /* writable views of the tables (the initialiser writes them) */
    static MiniMapColor &PlayerColourRef(unsigned slot) { return ::game::MiniMapPaletteState::Instance().playerColours[slot]; }
    static MiniMapColor &GroundColourRef(unsigned slot) { return ::game::MiniMapPaletteState::Instance().ground[slot]; }
    static int &LayerSwitchRef(unsigned category) { return ::game::MiniMapPaletteState::Instance().layerSwitches[category]; }
    static int &KindRef(unsigned kind) { return ::game::MiniMapPaletteState::Instance().kinds[kind]; }
    static int &CategoryRef(unsigned kind) { return ::game::MiniMapPaletteState::Instance().categories[kind]; }

    /* the colour of a player slot (0 to 11; at 0x7D1404, 12 bytes each) */
    const MiniMapColor &Player(unsigned slot) const
    {
        /* slot 0 (an object without a player) is, in the exe, the last 12 bytes of the trace ring in front of the table */
        if (slot == 0)
            return *reinterpret_cast<const MiniMapColor *>(&util::CTraceRing::Evaluation().entries[0x7FF].c);
        return ::game::MiniMapPaletteState::Instance().playerColours[slot];
    }

    /* the colour of the other objects: slot 12 of the same table */
    const MiniMapColor &OtherObjects() const
    {
        return Player(12);
    }

    /* the ground colour by the player slot of the territory (the table at 0x7D1520) */
    const MiniMapColor &Ground(unsigned slot) const
    {
        return ::game::MiniMapPaletteState::Instance().ground[slot];
    }

    /* the layer switch of a category (dwords at 0x7D1508, one per category) */
    bool LayerOn(MiniMapCategory category) const
    {
        return ::game::MiniMapPaletteState::Instance().layerSwitches[static_cast<int>(category)] != 0;
    }

    /* the category of an object kind (dwords at 0x7D1790, 256 entries keyed by the kind byte) */
    MiniMapCategory CategoryOf(simulation::ObjectKind kind) const
    {
        return static_cast<MiniMapCategory>(::game::MiniMapPaletteState::Instance().categories[static_cast<uint8_t>(kind)]);
    }

    /* the callback's result buffer (0x681E10): the colour the graphics engine reads after the callback returns */
    MiniMapColor &Result() const
    {
        return *reinterpret_cast<MiniMapColor *>(kResultBuffer);
    }
};

} /* namespace game */

#endif
