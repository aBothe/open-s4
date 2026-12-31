/* ChunkHeader.hpp - the 24-byte header in front of a packed data chunk of a map file. ChunkCodec::Encode (0x410F10) writes it
 * encrypted; the load functions of the lists take it decrypted and by value. The names are guesses, except that the sizes
 * and the count follow from how the codec and the loaders use them. */
#ifndef EDITOR_TOOLS_CHUNKHEADER_HPP
#define EDITOR_TOOLS_CHUNKHEADER_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace tools {

struct ChunkHeader {
    uint16_t type;        /* +0: the chunk's kind (7: 6-byte entries, 8: object records, 9: 8-byte entries) */
    uint16_t secondary;   /* +2: 0 in most chunks; the row in the teams chunk of a random map setup */
    uint32_t storedSize;  /* +4: packed bytes that follow the header */
    uint32_t decodedSize; /* +8 */
    uint32_t checksum;    /* +0xC: util::Crc32::Checksum16 of the packed bytes */
    uint32_t unknown10;   /* +0x10: written as 0 */
    uint32_t count;       /* +0x14: number of records */
};

static_assert(sizeof(ChunkHeader) == 0x18, "ChunkHeader is 24 bytes");
static_assert(offsetof(ChunkHeader, checksum) == 0xC, "ChunkHeader::checksum");
static_assert(offsetof(ChunkHeader, count) == 0x14, "ChunkHeader::count");

} // namespace tools
} // namespace editor

#endif
