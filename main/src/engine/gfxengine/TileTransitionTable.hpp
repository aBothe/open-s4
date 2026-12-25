/*
 * TileTransitionTable.hpp - the 39 x 39 table of four bytes that the landscape reads for a pair of ground types
 * (0x18C76C18, behind the LandscapeColourRamps). The meaning of the four bytes is not known. Its constructor, part of
 * 0x18C27ED0 (rebuilt), is a static initializer of GfxEngine.dll.
 */
#ifndef S4_TILETRANSITIONTABLE_HPP
#define S4_TILETRANSITIONTABLE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include <stdint.h>

namespace engine::gfxengine {

class TileTransitionTable {
public:
    static constexpr uint32_t kTypeCount = 39;

    static TileTransitionTable &Instance() { return *reinterpret_cast<TileTransitionTable *>((GFX_ADDR(S4R_landscapeColours) + 0x80)); }

    void Construct();

    uint8_t entry[kTypeCount][kTypeCount][4];
};
static_assert(sizeof(TileTransitionTable) == 0x5F1 * 4, "TileTransitionTable size");

} /* namespace engine::gfxengine */

#endif
