/*
 * GfxTable40ED8.hpp - GfxTable40ED8: the object at 0x18C40ED8, 0x10000 pairs of bytes (set by 0x18C04F20) and a dword
 * behind them. Its purpose is unknown, so it is named after its address. 0x18C04F00 (rebuilt) clears it.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXTABLE40ED8_HPP
#define S4R_ENGINE_GFXENGINE_GFXTABLE40ED8_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxTable40ED8 {
    static GfxTable40ED8 *Instance() { static GfxTable40ED8 value = {}; return &value; }

    uint8_t pairs[0x10000][2];   /* +0x00000 */
    uint32_t unknown20000;       /* +0x20000 */

    /* 0x18C04F00: clears 0xFFFF pairs (the last one is left as it is, as in the original) and the dword */
    void Clear();
    /* 0x18C04EF0 (thiscall, ret 0): clears the table and returns this */
    GfxTable40ED8 *Reset();
    /* 0x18C04F20 (thiscall, ret 0xC): sets the pair at index (no bounds check, as in the original) */
    void SetPair(uint32_t index, uint8_t first, uint8_t second);
};

static_assert(offsetof(GfxTable40ED8, unknown20000) == 0x20000, "unknown20000");

/* hook entry of 0x18C04F00 (thiscall) */
void CC_THISCALL S4R_GfxTable40ED8_Clear(GfxTable40ED8 *self);
/* hook entries of 0x18C04EF0 and 0x18C04F20 (thiscall) */
GfxTable40ED8 *CC_THISCALL S4R_GfxTable40ED8_Reset(GfxTable40ED8 *self);
void CC_THISCALL S4R_GfxTable40ED8_SetPair(GfxTable40ED8 *self, uint32_t index, uint8_t first, uint8_t second);

} // namespace engine::gfxengine

#endif
