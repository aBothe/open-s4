/* MapGeneralInformation.hpp - the 24 bytes at 0x457188: the map file's chunk of type 1. The member names are guesses,
 * except the width. */
#ifndef S4E_WORLD_MAPGENERALINFORMATION_HPP
#define S4E_WORLD_MAPGENERALINFORMATION_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace world {

struct MapGeneralInformation {
    uint32_t mapType;     /* +0 (1 for a new map; bits 0 and 1 decide which text chunks are saved) */
    uint32_t playerCount; /* +4 (8 for a new map; the slot count of a loaded player chunk) */
    uint32_t startResources; /* +8 (2 for a new map; guess) */
    uint32_t width;       /* +0xC */
    uint32_t unknown10;   /* +0x10 */
    uint32_t unknown14;   /* +0x14 */
};

static_assert(sizeof(MapGeneralInformation) == 0x18, "MapGeneralInformation is 24 bytes");
static_assert(offsetof(MapGeneralInformation, width) == 0xC, "MapGeneralInformation::width");

} // namespace world
} // namespace editor

#endif
