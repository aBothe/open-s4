#ifndef S4R_IO_CHUNKENTRY_HPP
#define S4R_IO_CHUNKENTRY_HPP

#include <stdint.h>

namespace io {

/* the element of a chunk tree: the pair {key, value} that insert takes and a node holds at +0x0C */
struct ChunkEntry {
    uint32_t key;
    void    *value;
};

} /* namespace io */

static_assert(sizeof(io::ChunkEntry) == 8, "io::ChunkEntry");

#endif
