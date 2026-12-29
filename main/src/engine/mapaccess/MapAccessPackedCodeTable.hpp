/*
 * MapAccessPackedCodeTable.hpp - engine::mapaccess::MapAccessPackedCodeTable, the encoder's code table (0x0C bytes, the
 * encoder's +0 pointer points to it). Names are guesses from the layout, as io::PackedCodeTable.
 *   +0x00 counts:     274 counts of the symbols (0x224 bytes); the encoder increments them
 *   +0x04 blockLeft:  symbols left before the next block header
 *   +0x08 table:      274 MapAccessPackedCode entries (0x448 bytes)
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDCODETABLE_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDCODETABLE_HPP

#include <stdint.h>
#include <stddef.h>
#include "engine/mapaccess/MapAccessPackedCode.hpp"

namespace engine {
namespace mapaccess {

struct MapAccessPackedCodeTable {
    uint16_t *counts;                /* +0x00 */
    int32_t blockLeft;               /* +0x04 */
    MapAccessPackedCode *table;      /* +0x08 */
};

static_assert(sizeof(MapAccessPackedCodeTable) == 0x0C, "MapAccessPackedCodeTable is 0x0C bytes");
static_assert(offsetof(MapAccessPackedCodeTable, blockLeft) == 0x04, "MapAccessPackedCodeTable::blockLeft");
static_assert(offsetof(MapAccessPackedCodeTable, table) == 0x08, "MapAccessPackedCodeTable::table");

} /* namespace mapaccess */
} /* namespace engine */

#endif
