/*
 * VertexBuffer.hpp - the landscape vertex buffer of the device (GfxDevice +0x00, the address of the 32-byte vertices that
 * TextureBatch fills), and the luminance tables of the software landscape mode.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_VERTEXBUFFER_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_VERTEXBUFFER_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

class VertexBuffer {
public:
    /* 0x18C2BA60: thiscall on the device object (bufferSlot is its first dword, the vertex buffer address), one stack
     * argument (the vertex count), ret 4. Releases the previous buffer (and the luminance tables with it), allocates
     * count vertices of 32 bytes, and when LandscapeHardwareActive() is clear (software mode) the luminance tables. Returns true
     * when everything was allocated; false after a trace message when the vertices or the luminance tables did not fit. */
    static bool Allocate(uint32_t *bufferSlot, int32_t count);
};

} // namespace engine::gfxengine::landscape

#endif
