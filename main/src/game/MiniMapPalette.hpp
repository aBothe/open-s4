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
    /* the tables (fixed addresses of the game's data) */
    static inline const uint32_t kPlayerColourTable = EXE_ADDRESS(0x007D1404u); /* 13 MiniMapColor slots, 12 bytes each */
    static inline const uint32_t kGroundColourTable = EXE_ADDRESS(0x007D1520u); /* MiniMapColor by the player slot of the territory */
    static inline const uint32_t kLayerSwitchTable  = EXE_ADDRESS(0x007D1508u); /* 6 dwords, one per MiniMapCategory */
    static inline const uint32_t kKindTable         = EXE_ADDRESS(0x007D1580u); /* 132 dwords by object kind; its meaning is not known */
    static inline const uint32_t kCategoryTable     = EXE_ADDRESS(0x007D1790u); /* dwords by object kind; the initialiser fills kinds 0 to 131 */
    static inline const uint32_t kResultBuffer      = EXE_ADDRESS(0x00681E10u); /* the callback's result buffer */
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
    static MiniMapColor &PlayerColourRef(unsigned slot) { return reinterpret_cast<MiniMapColor *>(kPlayerColourTable)[slot]; }
    static MiniMapColor &GroundColourRef(unsigned slot) { return reinterpret_cast<MiniMapColor *>(kGroundColourTable)[slot]; }
    static int &LayerSwitchRef(unsigned category) { return reinterpret_cast<int *>(kLayerSwitchTable)[category]; }
    static int &KindRef(unsigned kind) { return reinterpret_cast<int *>(kKindTable)[kind]; }
    static int &CategoryRef(unsigned kind) { return reinterpret_cast<int *>(kCategoryTable)[kind]; }

    /* the colour of a player slot (0 to 11; the table at 0x7D1404, 12 bytes each) */
    const MiniMapColor &Player(unsigned slot) const
    {
        return reinterpret_cast<const MiniMapColor *>(kPlayerColourTable)[slot];
    }

    /* the colour of the other objects: slot 12 of the same table */
    const MiniMapColor &OtherObjects() const
    {
        return Player(12);
    }

    /* the ground colour by the player slot of the territory (the table at 0x7D1520) */
    const MiniMapColor &Ground(unsigned slot) const
    {
        return reinterpret_cast<const MiniMapColor *>(kGroundColourTable)[slot];
    }

    /* the layer switch of a category (dwords at 0x7D1508, one per category) */
    bool LayerOn(MiniMapCategory category) const
    {
        return reinterpret_cast<const int *>(kLayerSwitchTable)[static_cast<int>(category)] != 0;
    }

    /* the category of an object kind (dwords at 0x7D1790, 256 entries keyed by the kind byte) */
    MiniMapCategory CategoryOf(simulation::ObjectKind kind) const
    {
        return static_cast<MiniMapCategory>(reinterpret_cast<const int *>(kCategoryTable)[static_cast<uint8_t>(kind)]);
    }

    /* the callback's result buffer (0x681E10): the colour the graphics engine reads after the callback returns */
    MiniMapColor &Result() const
    {
        return *reinterpret_cast<MiniMapColor *>(kResultBuffer);
    }
};

} /* namespace game */

#endif
