/* RowMaxHeights.cpp - see RowMaxHeights.hpp */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RowMaxHeights.hpp"

namespace engine::gfxengine {

/* 0x18C2C1F0: the byte compare is of zero-extended values */
void RowMaxHeights::Build(const uint8_t *cells, int32_t mapSize)
{
    for (int32_t row = 0; row < mapSize; ++row) {
        const uint8_t *cell = cells + static_cast<uint32_t>(row) * static_cast<uint32_t>(mapSize) * 4u;
        uint8_t max = 0;
        for (int32_t i = 0; i < mapSize; ++i, cell += 4) {
            if (*cell > max)
                max = *cell;
        }
        Table()[row] = max;
    }
}

} /* namespace engine::gfxengine */
