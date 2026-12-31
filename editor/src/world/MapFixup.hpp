/* MapFixup.hpp - the bits of the second argument of 0x41D1F0 (MapGrids::Fixup). The names are guesses from what each
 * bit does to the grids. */
#ifndef S4E_WORLD_MAPFIXUP_HPP
#define S4E_WORLD_MAPFIXUP_HPP

#include <stdint.h>

namespace editor {
namespace world {

enum MapFixup : uint32_t {
    kFixupNewGround = 0x2,
    kFixupResetMapObjects = 0x4,
    kFixupBlockEdgeCells = 0x8,
    kFixupShoreAndBorderGround = 0x10,
    kFixupConvertOldGroundTypes = 0x20,
    kFixupFlattenEdges = 0x40,
    kFixupMarkTerritory = 0x80,
    kFixupClearStateBits = 0x100,
    kFixupClearStateByte = 0x200,
    kFixupBlockByGroundTable = 0x400,
    kFixupNoEffect = 0x800, /* 0x41BC20 passes it; 0x41D1F0 does not test it */
    kFixupClearShading = 0x1000,
    kFixupCopyShadingFlags = 0x2000,
    kFixupClearBlockedFlags = 0x4000
};

} // namespace world
} // namespace editor

#endif
