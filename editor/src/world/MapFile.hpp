/* MapFile.hpp - loading and saving of a map file (0x41BC20, 0x41C6B0): a checksum of four bytes, a version (0x1F or 0x28),
 * then chunks, each behind an encrypted ChunkHeader, ended by the chunk of type 0. Static: no object. */
#ifndef S4E_WORLD_MAPFILE_HPP
#define S4E_WORLD_MAPFILE_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class MapFile {
public:
    /* 0x41BC20 (cdecl, two arguments: the path, the map width in and out; ret; returns a MapLoadResult) */
    static int32_t CC_CDECL Load(const char *path, int32_t *mapWidth);

    /* 0x41C6B0 (cdecl, three arguments: the path, whether to write the editor marker chunk (0x40), whether to write the
     * second marker chunk (0x41); ret; returns 1 or 0) */
    static int32_t CC_CDECL Save(const char *path, int32_t writeEditorMarker, int32_t writeSecondMarker);
};

} // namespace world
} // namespace editor

#endif
