/*
 * GpuImage.hpp - GpuImage: the OpenGL copy of a surface's pixels, and which of the two is newer. The memory is uploaded
 * when the GPU is about to use it, and read back when the CPU is about to touch a surface the GPU has drawn to. A
 * surface that no device uses never gets a texture. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_GPUIMAGE_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_GPUIMAGE_HPP

#include "engine/gfxengine/opengl/hardware/SurfacePixels.hpp"
#include <windows.h>
#include <stdint.h>

namespace engine::gfxengine::opengl {

class GpuImage {
public:
    /* the CPU is about to read or write the pixels; `replaced`: all of them are about to be overwritten */
    void BeforeCpuAccess(const SurfacePixels &pixels, bool replaced = false);
    void CpuWritten() { cpuNewer = true; }

    /* the texture with the current pixels, bound to GL_TEXTURE_2D; a context must be current */
    unsigned Texture(const SurfacePixels &pixels);
    /* binds a framebuffer that draws into the texture */
    bool BindTarget(const SurfacePixels &pixels);
    void Drawn() { gpuNewer = true; }
    /* copies pixels from elsewhere (`rowPixels` to a row) into `area` of the texture; `pixels` gives its size and
     * format, without bits: the texture has no copy in memory. A context must be current */
    void Write(const SurfacePixels &pixels, const RECT &area, const uint16_t *source, uint32_t rowPixels);
    /* the context of the texture is gone */
    bool Lost() const;

    /* the current pixels are only on the GPU: copies and fills can stay there */
    bool OnGpu() const;
    /* copies `from` of `source` (which is OnGpu) to `dest`; `replaced`: all pixels of this image are overwritten */
    bool Blit(const SurfacePixels &pixels, const RECT &dest, GpuImage &source, const SurfacePixels &sourcePixels,
              const RECT &from, bool replaced);
    /* copies `from` to `dest` of the same size within this image (which is OnGpu); the two may overlap */
    bool Move(const SurfacePixels &pixels, const RECT &dest, const RECT &from);
    /* draws `from` of the CPU pixels `source` to `dest` (stretched to its size), limited to `clip`, without the pixels
     * of the colour `key` when `keyed` */
    bool Draw(const SurfacePixels &pixels, const RECT &dest, const RECT &clip, const uint16_t *source,
              uint32_t sourcePitch, const RECT &from, bool keyed, uint16_t key);
    bool Fill(const SurfacePixels &pixels, const RECT &rect, uint16_t colour);

    void Free();

private:
    uint32_t generation = 0;
    unsigned texture = 0;
    unsigned framebuffer = 0;
    bool cpuNewer = true;
    bool gpuNewer = false;
};

} // namespace engine::gfxengine::opengl

#endif
