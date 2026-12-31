/* GfxObjectInfo.hpp - the 0x2D0 bytes at 0x4852B0 that the object layer callback 0x41B470 fills and returns to the graphics
 * engine (its SGfxObjectInfo). Only the members that the callback writes itself are named (guesses); the rest is written by
 * the functions it calls. */
#ifndef S4E_WORLD_GFXOBJECTINFO_HPP
#define S4E_WORLD_GFXOBJECTINFO_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace world {

struct GfxObjectInfo {
    uint8_t unknown000[0x2C8];
    uint8_t layerFlags; /* +0x2C8 */
    uint8_t unknown2C9;
    uint8_t visible; /* +0x2CA */
    uint8_t player;  /* +0x2CB */
    uint8_t unknown2CC[4];
};

static_assert(sizeof(GfxObjectInfo) == 0x2D0, "GfxObjectInfo is 0x2D0 bytes");
static_assert(offsetof(GfxObjectInfo, layerFlags) == 0x2C8, "GfxObjectInfo::layerFlags");

} // namespace world
} // namespace editor

#endif
