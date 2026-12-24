/*
 * TextureBatch.hpp - the landscape triangles of one texture slot are collected as vertices (32 bytes each, from the
 * start of the device's vertex buffer to VertexEnd()) and drawn together: with DrawPrimitive in hardware mode, one by
 * one with SoftwareTriangle in software mode. Choosing another slot draws the batch and switches the texture.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_TEXTUREBATCH_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_TEXTUREBATCH_HPP

#include <stdint.h>

namespace engine::gfxengine {
class GfxDevice;
}

namespace engine::gfxengine::landscape {

class TextureBatch {
public:
    /* draws the vertices collected so far; VertexEnd() is not moved. addOrigin: in hardware mode, add GfxViewState::OriginX/Y to
     * the vertices first when VerticesNeedOrigin() is set (the flushes at the end of a draw do not) */
    static void Flush(GfxDevice *device, bool addOrigin);

    /* when slot is not the batch's slot: flushes, empties the batch and binds the slot's texture */
    static void Switch(GfxDevice *device, int32_t slot);

    /* the texture slot of a triangle from its table index, then the u/v of the triangle's three vertices. One function
     * per triangle kind; both are thiscall on the device object in the original (ret 4) */
    static void SelectFirst(GfxDevice *device, int32_t index);    /* 0x18C278C0 */
    static void SelectSecond(GfxDevice *device, uint32_t index);  /* 0x18C27AE0 */

    /* 0x18C27750 (thiscall on the device, no stack argument, ret 0): clears the 44 landscape texture pointers of the
     * device (+0x48) and the batch's texture slot, and the texture table at 0x18CA0804 (GfxDrawBuffers::TextureTable) */
    static void ClearTable(GfxDevice *device);
};

/* hook entries (the original conventions), installed by GfxEngineHooks.cpp */
void CC_THISCALL S4R_TextureBatch_SelectFirst(GfxDevice *self, int32_t index);
void CC_THISCALL S4R_TextureBatch_SelectSecond(GfxDevice *self, uint32_t index);
void CC_THISCALL S4R_TextureBatch_ClearTable(GfxDevice *self);

} // namespace engine::gfxengine::landscape

#endif
