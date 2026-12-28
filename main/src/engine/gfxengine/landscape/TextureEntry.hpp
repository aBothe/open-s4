/*
 * TextureEntry.hpp - the texture of a triangle whose corners have two different ground types: a table by the pair of
 * types gives the entry, the entry and the column's variant give the u/v record of the three vertices. The original has
 * this lookup inline wherever it picks a triangle's texture.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_TEXTUREENTRY_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_TEXTUREENTRY_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::landscape {

struct TextureEntry {
    uint32_t address; /* of the entry: bytes 0 and 1 place its first record, byte 2 is the texture, byte 3 masks the variant */
    uint32_t uv;      /* the u/v record (six dwords, two per vertex) */

    /* a byte of the entry at address (the table is in the landscape colours block, 0x18C76B98 + 0x80) */
    static uint8_t &EntryByte(uint32_t address, uint32_t offset) { return GAME_VAR(uint8_t, address + offset); }

    /* first, second: drawn kinds (CornerSample::drawnKind); records: the u/v table of the triangle's shape */
    static TextureEntry Find(int32_t first, int32_t second, int32_t variant, uint32_t records)
    {
        const uint32_t pair = TextureKindByte(static_cast<uint32_t>(first)) * 39u
                              + TextureKindByte(static_cast<uint32_t>(second));
        const uint32_t address = (GFX_ADDR(S4R_landscapeColours) + 0x80) + pair * 4u;
        const uint32_t record = (EntryByte(address, 3) & static_cast<uint32_t>(variant) & 0xFFu)
                                + EntryByte(address, 0) * 4u + EntryByte(address, 1);
        return {address, records + record * (9u * 16u)};
    }
};

} // namespace engine::gfxengine::landscape

#endif
