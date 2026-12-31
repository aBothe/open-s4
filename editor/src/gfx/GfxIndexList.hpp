/* GfxIndexList.hpp - an index list (.gil, .dil, .jil, .sil) of the editor's GfxManager: a file read into memory, 0x14 bytes
 * of header and one dword per entry. The same record as the game's resources::GfxIndexList. */
#ifndef S4E_GFX_GFXINDEXLIST_HPP
#define S4E_GFX_GFXINDEXLIST_HPP

#include <stdint.h>

namespace editor {

struct GfxIndexList {
    uint32_t *data;  /* data[5 + i]: entry i */
    uint32_t  count;
};

static_assert(sizeof(GfxIndexList) == 8, "editor::GfxIndexList");

} // namespace editor

#endif
