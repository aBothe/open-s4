/*
 * TerrainColourTable.hpp - the minimap colours of the landscape types (0x18C665C8): for each of the 256 type ids the
 * 555 colour and, behind them, the colour as three bytes (MiniMapRenderer::TerrainColours reads those).
 * Its constructor 0x18C11320 (rebuilt) is a static initializer of GfxEngine.dll.
 */
#ifndef S4_TERRAINCOLOURTABLE_HPP
#define S4_TERRAINCOLOURTABLE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/MiniMapRenderer.hpp"

namespace engine::gfxengine {

class TerrainColourTable {
public:
    static constexpr uint32_t kTypeCount = 256;

    static TerrainColourTable &Instance() { return *reinterpret_cast<TerrainColourTable *>(GFX_ADDR(S4R_terrainColours)); }

    void Construct(); /* 0x18C11320 */

    uint16_t packed[kTypeCount];       /* +0x000, 555 */
    MiniMapRenderer::TerrainColour colours[kTypeCount]; /* +0x200 */
};
static_assert(offsetof(TerrainColourTable, colours) == 0x200, "colours");
static_assert(sizeof(TerrainColourTable) == 0x500, "TerrainColourTable size");

} /* namespace engine::gfxengine */

#endif
