/*
 * TextureBatch_ClearTable.cpp - TextureBatch::ClearTable, 0x18C27750 of GfxEngine.dll (rebuilt).
 *
 * Convention (from the prologue and the ret): thiscall, ecx = the device object (`mov edx,ecx`); no stack argument; ret 0.
 * The body writes zero to 44 dwords at 0x18CA0804 (the texture table), zero to the batch's texture slot 0x18CA11CC, and
 * zero to 44 dwords at device+0x48 (the landscape texture pointers of GfxDeviceFields). eax is not a result.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"

namespace engine::gfxengine::landscape {

/* 0x18C27750 */
void TextureBatch::ClearTable(GfxDevice *device)
{
    uint32_t *table = GfxDrawBuffers::TextureTable();
    for (uint32_t i = 0; i < GfxDrawBuffers::kTextureCount; ++i)
        table[i] = 0;                                    /* xor eax,eax; rep stosd at 0x18CA0804 */

    TextureSlot() = 0;                                   /* mov [0x18ca11cc],eax */

    GfxDeviceFields *fields = GfxDeviceFields::Of(device);
    for (uint32_t i = 0; i < GfxDeviceFields::kLandscapeTextureCount; ++i)
        fields->landscapeTextures[i] = nullptr;          /* lea edi,[edx+0x48]; rep stosd */
}

/* hook entry of 0x18C27750 (thiscall on the device, no stack argument, ret 0) */
void CC_THISCALL S4R_TextureBatch_ClearTable(GfxDevice *self)
{
    TextureBatch::ClearTable(self);
}

} // namespace engine::gfxengine::landscape
