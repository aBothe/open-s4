/*
 * HelperShadow.hpp - the hook entries of the three helpers of the hardware object draws. Each entry runs the port. With
 * S4REBUILD_HELPERDIFF=N set, every Nth call is compared first: the original and then the port run with the functions of
 * CacheCalls.hpp (and, for the cached picture, the cache entry draw) replaced by recorders and a private buffer as the
 * locked texture; the calls, the buffer, the data sections, the device and its cache managers and the result are
 * compared, the memory is put back, and the original runs for real.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_HELPERSHADOW_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_HELPERSHADOW_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class HelperShadow {
public:
    static uint8_t CC_CDECL CachedPicture(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                                          uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12);
    static void CC_CDECL Blit(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                              uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13,
                              uint32_t a14);
    static void CC_CDECL CacheEntry(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                                    uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
