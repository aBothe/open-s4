/* game/MiniMapPalette.hpp - the minimap palette: the colours of the players, the other objects and the ground, the layer switches and the
   category of each object kind. Read through the accessor each time (the globals are fixed addresses in the game's data).
   Colour slots: a player's colour is the slot of its player index (0 to 11); the slot 12 is the colour of the other objects.
   The ground colour is by the player slot of the territory. */
#ifndef S4R_GAME_MINIMAPPALETTE_HPP
#define S4R_GAME_MINIMAPPALETTE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/MiniMapColor.hpp"
#include "game/MiniMapCategory.hpp"

namespace game {

/* the object key used for a settler that has a role (the flags & 0xF test), not an object kind of the table: a key of the category table */
constexpr simulation::ObjectKind kSettlerWithRoleKey = static_cast<simulation::ObjectKind>(0x16);

class MiniMapPalette {
public:
    static MiniMapPalette Get()
    {
        return MiniMapPalette();
    }

    /* the colour of a player slot (0 to 11; the table at 0x7D1404, 12 bytes each) */
    const MiniMapColor &Player(unsigned slot) const
    {
        return reinterpret_cast<const MiniMapColor *>(0x007D1404u)[slot];
    }

    /* the colour of the other objects: slot 12 of the same table */
    const MiniMapColor &OtherObjects() const
    {
        return Player(12);
    }

    /* the ground colour by the player slot of the territory (the table at 0x7D1520) */
    const MiniMapColor &Ground(unsigned slot) const
    {
        return reinterpret_cast<const MiniMapColor *>(0x007D1520u)[slot];
    }

    /* the layer switch of a category (dwords at 0x7D1508, one per category) */
    bool LayerOn(MiniMapCategory category) const
    {
        return reinterpret_cast<const int *>(0x007D1508u)[static_cast<int>(category)] != 0;
    }

    /* the category of an object kind (dwords at 0x7D1790, 256 entries keyed by the kind byte) */
    MiniMapCategory CategoryOf(simulation::ObjectKind kind) const
    {
        return static_cast<MiniMapCategory>(reinterpret_cast<const int *>(0x007D1790u)[static_cast<uint8_t>(kind)]);
    }

    /* the callback's result buffer (0x681E10): the colour the graphics engine reads after the callback returns */
    MiniMapColor &Result() const
    {
        return *reinterpret_cast<MiniMapColor *>(0x00681E10u);
    }
};

} /* namespace game */

#endif
