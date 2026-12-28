/*
 * TileTriple.hpp - the three corner tiles of a triangle, adjusted to a combination that has a texture (TileTriple.cpp).
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_TILETRIPLE_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_TILETRIPLE_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

class TileTriple {
public:
    /* 0x18C2BE80: cdecl, six stack arguments; returns the eax the original leaves at its ret */
    static uint32_t Resolve(int32_t *firstTile, int32_t *secondTile, int32_t *thirdTile, uint8_t *distinctFlag,
                            uint32_t selectByte, uint32_t *out);
};

/* hook entry of 0x18C2BE80 (cdecl, six stack arguments, returns eax) */
uint32_t CC_CDECL S4R_TileTriple_Resolve(int32_t *firstTile, int32_t *secondTile, int32_t *thirdTile, uint8_t *distinctFlag,
                                         uint32_t selectByte, uint32_t *out);

} // namespace engine::gfxengine::landscape

#endif
