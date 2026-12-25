/*
 * IndexWaveTable.hpp - the 18 SetIndexWave slots of GfxEngine.dll at 0x18C66544: one value byte and one index dword
 * per slot (slot 0 is SetIndexWave1).
 */
#ifndef S4R_ENGINE_GFXENGINE_INDEXWAVETABLE_HPP
#define S4R_ENGINE_GFXENGINE_INDEXWAVETABLE_HPP

#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct IndexWaveTable {
    static constexpr int kSlots = 18;

    uint8_t values[kSlots];   /* 0x18C66544 */
    uint8_t reserved12[2];
    uint32_t indices[kSlots]; /* 0x18C66558 */

    static IndexWaveTable &Instance() { return GAME_VAR(IndexWaveTable, (GFX_ADDR(S4R_objectRecords) + 0x678)); }

    /* the store of SetIndexWave<wave>, wave 1..18 */
    void Store(int wave, uint32_t index, uint8_t value)
    {
        values[wave - 1] = value;
        indices[wave - 1] = index;
    }
};

static_assert(offsetof(IndexWaveTable, indices) == 0x14, "IndexWaveTable::indices");
static_assert(sizeof(IndexWaveTable) == 0x5C, "IndexWaveTable size");

} /* namespace engine::gfxengine */

#endif
