/* MapVersionBlock.hpp - the 20 bytes of the map file's chunk of type 0x42: the versions the map was saved with. */
#ifndef S4E_WORLD_MAPVERSIONBLOCK_HPP
#define S4E_WORLD_MAPVERSIONBLOCK_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace world {

struct MapVersionBlock {
    uint16_t editorVersion;  /* +0: 10 (the load converts older maps) */
    uint16_t mapDataVersion; /* +2: the word at +0x51B94 of the object of 0x48DB04 (guess) */
    uint16_t catalogVersion; /* +4: the word at +0x490 of the object of 0x48DB08 (guess) */
    uint8_t unused06[12];    /* +6: the original saves stack garbage here */
    uint8_t unknown12;       /* +0x12: 1 */
    uint8_t unused13;        /* +0x13: stack garbage in the original */
};

static_assert(sizeof(MapVersionBlock) == 0x14, "MapVersionBlock is 20 bytes");
static_assert(offsetof(MapVersionBlock, unknown12) == 0x12, "MapVersionBlock::unknown12");

} // namespace world
} // namespace editor

#endif
