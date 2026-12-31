/* ChunkCodec.hpp - packing and unpacking of a map file's data chunks (0x410E30, 0x410F10). Static: no object. The packed
 * format, the header's cipher and the checksum are the code of common\. */
#ifndef EDITOR_TOOLS_CHUNKCODEC_HPP
#define EDITOR_TOOLS_CHUNKCODEC_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace tools {

class ChunkCodec {
public:
    /* 0x410E30 (cdecl, three stack arguments; ret; returns 1 or 0 in eax): unpacks the inputSize bytes of buffer in place
     * to decodedSize bytes. */
    static int32_t CC_CDECL Decode(uint8_t *buffer, int32_t inputSize, int32_t decodedSize);

    /* 0x410F10 (cdecl, five stack arguments; ret; returns the bytes now in buffer, or 0 without memory): packs byteCount
     * bytes of buffer and writes the encrypted ChunkHeader and the packed bytes back into buffer. */
    static uint32_t CC_CDECL Encode(uint32_t type, uint32_t secondary, uint32_t byteCount, uint8_t *buffer, uint32_t count);

    /* 0x411010 (cdecl, two stack arguments: the bytes and their signed count; ret; returns eax): the 16-bit checksum of
     * util::Crc32, with the table filled first (the original's is filled by the static initialiser 0x411190). */
    static uint32_t CC_CDECL Checksum(const void *data, int32_t length);
};

} // namespace tools
} // namespace editor

#endif
