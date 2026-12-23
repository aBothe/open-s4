/*
 * GfxTable40ED8.cpp - 0x18C04F00 (rebuilt).
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/GfxTable40ED8.hpp"

namespace engine::gfxengine {

void GfxTable40ED8::Clear()
{
    memset(pairs, 0, 0x7FFF * 4 + 2);
    unknown20000 = 0;
}

void CC_THISCALL S4R_GfxTable40ED8_Clear(GfxTable40ED8 *self)
{
    self->Clear();
}

} // namespace engine::gfxengine
