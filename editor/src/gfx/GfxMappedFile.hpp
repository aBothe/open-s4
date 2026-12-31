/* GfxMappedFile.hpp - a file of the editor's GfxManager that is kept as a whole: the images (records at +0x824) and the
 * palette (records at +0x4). The same record as the game's resources::GfxMapped. */
#ifndef S4E_GFX_GFXMAPPEDFILE_HPP
#define S4E_GFX_GFXMAPPEDFILE_HPP

#include <stddef.h>
#include <stdint.h>

namespace io {
class CFileEx;
}

namespace editor {

struct GfxMappedFile {
    uint8_t     *data;   /* +0 */
    uint8_t      mapped; /* +4: 1: data is the mapping of `file`, else a heap block; not written for a palette */
    uint8_t      padding[3];
    io::CFileEx *file;   /* +8 */
    uint32_t     size;   /* +0xC */
};

static_assert(sizeof(GfxMappedFile) == 0x10, "editor::GfxMappedFile");

} // namespace editor

#endif
