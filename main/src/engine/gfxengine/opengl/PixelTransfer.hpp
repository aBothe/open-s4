/*
 * PixelTransfer.hpp - PixelTransfer: 16 bit pictures widened to 32 bit for the upload. A driver converts 16 bit data
 * itself, and an old Intel one does so at about 20 million pixels a second: 50 ms for one screen. Read-backs and
 * pictures with alpha stay 16 bit: 32 bit made the first slower and the second no faster. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_PIXELTRANSFER_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_PIXELTRANSFER_HPP

#include <stdint.h>

namespace engine::gfxengine::opengl {

class PixelTransfer {
public:
    /* `height` rows of `width` pixels, 555 or 565, `rowPixels` to a source row, as 0xFFRRGGBB without gaps; valid until
     * the next call */
    static const uint32_t *Widen(const uint16_t *source, uint32_t rowPixels, uint32_t width, uint32_t height,
                                 bool is555);
};

} // namespace engine::gfxengine::opengl

#endif
