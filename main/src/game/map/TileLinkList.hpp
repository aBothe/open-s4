/* game/map/TileLinkList.hpp - TileLinkList (the name is a guess): one link list of a tile, a block of words in the word pool at
   0x873E04 (TileLinks works on it). The entry count, the byte 0xFD, the head word and one word per entry. */
#ifndef S4R_GAME_MAP_TILELINKLIST_HPP
#define S4R_GAME_MAP_TILELINKLIST_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::map {

struct TileLinkList {
    uint8_t  count;
    uint8_t  marker;
    uint16_t head;
    uint16_t entries[];
};

static_assert(offsetof(TileLinkList, marker) == 0x1, "TileLinkList::marker");
static_assert(offsetof(TileLinkList, head) == 0x2, "TileLinkList::head");
static_assert(offsetof(TileLinkList, entries) == 0x4, "TileLinkList::entries");

} // namespace game::map

#endif
