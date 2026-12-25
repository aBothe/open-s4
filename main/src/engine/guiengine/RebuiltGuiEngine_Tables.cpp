/* RebuiltGuiEngine_Tables.cpp - BuildRampTables (0x18801000 of GuiEngine2.dll): the three byte tables at 0x1880B780 (32 bytes),
 * 0x1880B740 (64 bytes) and 0x1880B648 (96 bytes). Checked against the listing: the loops run 32, 64 and 96 times; the
 * multiply by 0x66666667 with the shift of 2 is i*4/10 (the table index is 4 * i), the clamp is at 31 and 63; the multiply by
 * 0x55555556 is i / 3. The routine takes no arguments and returns nothing (plain ret). */
#include <stdint.h>
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/blit/GuiRampTables.hpp"

extern "C" {
uint8_t S4RGui_RampTable32[kRampTable32Size];
uint8_t S4RGui_RampTable64[kRampTable64Size];
uint8_t S4RGui_RampTable96[kRampTable96Size];
}

namespace engine::guiengine {

/* 0x18801000 (cdecl, no arguments): fills the three tables */
void CC_CDECL RebuiltGuiEngine::BuildRampTables(void)
{
    uint8_t *a = S4RGui_RampTable32;
    for (uint32_t i = 0; i < kRampTable32Size; ++i) {
        uint32_t v = i + (4 * i) / 10;
        a[i] = static_cast<uint8_t>(v > kRampTable32Size - 1 ? kRampTable32Size - 1 : v);
    }
    uint8_t *b = S4RGui_RampTable64;
    for (uint32_t i = 0; i < kRampTable64Size; ++i) {
        uint32_t v = i + (4 * i) / 10;
        b[i] = static_cast<uint8_t>(v > kRampTable64Size - 1 ? kRampTable64Size - 1 : v);
    }
    uint8_t *c = S4RGui_RampTable96;
    for (uint32_t i = 0; i < kRampTable96Size; ++i)
        c[i] = static_cast<uint8_t>(i / 3);
}

} /* namespace engine::guiengine */
