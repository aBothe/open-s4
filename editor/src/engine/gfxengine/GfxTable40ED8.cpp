/*
 * GfxTable40ED8.cpp - 0x18C04F00 (rebuilt).
 */
#include <string.h>
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxTable40ED8.hpp"

namespace engine::gfxengine {

void GfxTable40ED8::Clear()
{
    memset(pairs, 0, 0x7FFF * 4 + 2);
    unknown20000 = 0;
}

GfxTable40ED8 *GfxTable40ED8::Reset()
{
    Clear();
    return this;
}

void GfxTable40ED8::SetPair(uint32_t index, uint8_t first, uint8_t second)
{
    pairs[index][0] = first;
    pairs[index][1] = second;
}

void CC_THISCALL S4R_GfxTable40ED8_Clear(GfxTable40ED8 *self)
{
    self->Clear();
}

GfxTable40ED8 *CC_THISCALL S4R_GfxTable40ED8_Reset(GfxTable40ED8 *self)
{
    return self->Reset();
}

void CC_THISCALL S4R_GfxTable40ED8_SetPair(GfxTable40ED8 *self, uint32_t index, uint8_t first, uint8_t second)
{
    self->SetPair(index, first, second);
}

} // namespace engine::gfxengine
