#pragma once

#include "io/CMapFile.hpp"

namespace io {

/* the pair<iterator, bool> that a chunk tree's insert writes */
struct ChunkInsertResult {
    MapNode *node;
    uint8_t  inserted;
};

} /* namespace io */

static_assert(sizeof(io::ChunkInsertResult) == 8, "io::ChunkInsertResult");
