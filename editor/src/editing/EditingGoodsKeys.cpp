/* EditingGoodsKeys.cpp - 0x42A380 (cdecl, one argument, ret). The table holds the string for each index
 * (42 entries from the jump table at 0x42A494; each target is a "mov eax, imm; ret"). */
#include "editing/EditingGoodsKeys.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uint32_t kFirstIndex = 1;
constexpr uint32_t kKeyCount = 42;

/* the strings of S4Editor.exe in index order (index 1 first) */
constexpr const char *kKeys[kKeyCount] = {
    "Goods.AGAVE",
    "Goods.AMMO",
    "Goods.ARMOR",
    "Goods.AXE",
    "Goods.BATTLEAXE",
    "Goods.BLOWGUN",
    "Goods.BOARD",
    "Goods.BOW",
    "Goods.BREAD",
    "Goods.COAL",
    "Goods.FISH",
    "Goods.FLOUR",
    "Goods.GOAT",
    "Goods.GOLDBAR",
    "Goods.GOLDORE",
    "Goods.GRAIN",
    "Goods.GUNPOWDER",
    "Goods.HAMMER",
    "Goods.HONEY",
    "Goods.IRONBAR",
    "Goods.IRONORE",
    "Goods.LOG",
    "Goods.MEAD",
    "Goods.MEAT",
    "Goods.PICKAXE",
    "Goods.PIG",
    "Goods.ROD",
    "Goods.SAW",
    "Goods.SCYTHE",
    "Goods.SHEEP",
    "Goods.SHOVEL",
    "Goods.STONE",
    "Goods.SULFUR",
    "Goods.SWORD",
    "Goods.TEQUILA",
    "Goods.WATER",
    "Goods.WINE",
    "Goods.BACKPACKCATAPULT",
    "Goods.GOOSE",
    "Goods.EXPLOSIVEARROW",
    "Goods.SUNFLOWEROIL",
    "Goods.SUNFLOWER",
};

} // namespace

const char *GoodsKeys::Key(uint32_t index) {
    uint32_t position = index - kFirstIndex;
    if (position >= kKeyCount)
        return nullptr; /* the original leaves 0 in eax */
    return kKeys[position];
}

const char *CC_CDECL S4R_GoodsKeys_Key(uint32_t index) { return GoodsKeys::Key(index); }

} // namespace editing
} // namespace editor
