/*
 * LandscapeShadeTable.hpp - the diffuse and specular colours of the landscape vertices: 128 KB at 0x18C783DC, +0x1844 in
 * the object that starts with the LandscapeColourRamps (0x18C76B98) and holds the TileTransitionTable. The last loop of
 * 0x18C27ED0 (a static initializer of GfxEngine.dll) fills it. The landscape draws read it by byte offset; the entries
 * from +0x1000 on are also read as the cell flags (CellFlagTable). The names of the four indices are a GUESS.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPESHADETABLE_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPESHADETABLE_HPP

#include <stdint.h>
#include "engine/gfxengine/LandscapeColourRamps.hpp"

namespace engine::gfxengine {

class LandscapeShadeTable {
public:
    struct Entry {
        uint32_t diffuse, specular;
    };

    static constexpr uint32_t kOffsetFromRamps = 0x1844;

    static LandscapeShadeTable &Behind(LandscapeColourRamps &ramps)
    { return *reinterpret_cast<LandscapeShadeTable *>(reinterpret_cast<uint8_t *>(&ramps) + kOffsetFromRamps); }

    /* the loop 0x18C2B79A - 0x18C2BA45; the ramps must be filled */
    void Construct(const LandscapeColourRamps &ramps);

    Entry entry[16][16][8][8]; /* [weight][level][first][second] */
};
static_assert(sizeof(LandscapeShadeTable) == 0x20000, "LandscapeShadeTable size");

} /* namespace engine::gfxengine */

#endif
