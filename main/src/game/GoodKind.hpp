/* game/GoodKind.hpp - GoodKind: the good ids of the game, all 43. The numbers and names are those of the {id, name} table
   the exe keeps for its script engine. */
#ifndef S4R_GOODKIND_HPP
#define S4R_GOODKIND_HPP

namespace game::simulation {

enum class GoodKind : int {
    NoGood = 0x00,   /* GOOD_NO_GOOD */
    Agave = 0x01,   /* GOOD_AGAVE */
    Ammo = 0x02,   /* GOOD_AMMO */
    Armor = 0x03,   /* GOOD_ARMOR */
    Axe = 0x04,   /* GOOD_AXE */
    Battleaxe = 0x05,   /* GOOD_BATTLEAXE */
    Blowgun = 0x06,   /* GOOD_BLOWGUN */
    Board = 0x07,   /* GOOD_BOARD */
    Bow = 0x08,   /* GOOD_BOW */
    Bread = 0x09,   /* GOOD_BREAD */
    Coal = 0x0A,   /* GOOD_COAL */
    Fish = 0x0B,   /* GOOD_FISH */
    Flour = 0x0C,   /* GOOD_FLOUR */
    Goat = 0x0D,   /* GOOD_GOAT */
    Goldbar = 0x0E,   /* GOOD_GOLDBAR */
    Goldore = 0x0F,   /* GOOD_GOLDORE */
    Grain = 0x10,   /* GOOD_GRAIN */
    Gunpowder = 0x11,   /* GOOD_GUNPOWDER */
    Hammer = 0x12,   /* GOOD_HAMMER */
    Honey = 0x13,   /* GOOD_HONEY */
    Ironbar = 0x14,   /* GOOD_IRONBAR */
    Ironore = 0x15,   /* GOOD_IRONORE */
    Log = 0x16,   /* GOOD_LOG */
    Mead = 0x17,   /* GOOD_MEAD */
    Meat = 0x18,   /* GOOD_MEAT */
    Pickaxe = 0x19,   /* GOOD_PICKAXE */
    Pig = 0x1A,   /* GOOD_PIG */
    Rod = 0x1B,   /* GOOD_ROD */
    Saw = 0x1C,   /* GOOD_SAW */
    Scythe = 0x1D,   /* GOOD_SCYTHE */
    Sheep = 0x1E,   /* GOOD_SHEEP */
    Shovel = 0x1F,   /* GOOD_SHOVEL */
    Stone = 0x20,   /* GOOD_STONE */
    Sulfur = 0x21,   /* GOOD_SULFUR */
    Sword = 0x22,   /* GOOD_SWORD */
    Tequila = 0x23,   /* GOOD_TEQUILA */
    Water = 0x24,   /* GOOD_WATER */
    Wine = 0x25,   /* GOOD_WINE */
    Backpackcatapult = 0x26,   /* GOOD_BACKPACKCATAPULT */
    Goose = 0x27,   /* GOOD_GOOSE */
    Explosivearrow = 0x28,   /* GOOD_EXPLOSIVEARROW */
    Sunfloweroil = 0x29,   /* GOOD_SUNFLOWEROIL */
    Sunflower = 0x2A,   /* GOOD_SUNFLOWER */
};

constexpr int kGoodKindCount = 43;

}

#endif
