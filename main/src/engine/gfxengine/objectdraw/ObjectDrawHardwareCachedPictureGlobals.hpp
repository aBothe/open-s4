/*
 * ObjectDrawHardwareCachedPictureGlobals.hpp - the GfxEngine.dll scratch globals of the hardware object draw helper
 * 0x18C0BCB0 (ObjectDrawHardwareCachedPicture). The names are GUESSES from what the helper writes them for; the
 * addresses are in the comments. The helper writes them before its pixel loop and reads them back in the loop.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARECACHEDPICTUREGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARECACHEDPICTUREGLOBALS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawHardwareCachedPictureGlobals {
    /* 0x18C40EA0: bytes per surface row of the locked texture (the pitch that LockSurface4 returned) */
    static int32_t &Pitch() { return GAME_VAR(int32_t, 0x18C40EA0); }
    /* 0x18C40E40: pixels per source row (the width the helper was called with) */
    static int32_t &Width() { return GAME_VAR(int32_t, 0x18C40E40); }
    /* 0x18C40E8C: rows of the picture (the height the helper was called with) */
    static int32_t &Height() { return GAME_VAR(int32_t, 0x18C40E8C); }
    /* 0x18C40E84: first destination pixel of the locked texture */
    static uint32_t &Dst() { return GAME_VAR(uint32_t, 0x18C40E84); }
    /* 0x18C40E4C: the scaled source row (the palette row of the picture, 16-bit pixels) */
    static uint32_t &SourceRow() { return GAME_VAR(uint32_t, 0x18C40E4C); }
    /* 0x18C60F08: the stream of the picture */
    static uint32_t &Stream() { return GAME_VAR(uint32_t, 0x18C60F08); }
    /* 0x18C40EB8: the value the step pointer (0x18C76318) held when the pixel loop started */
    static int32_t &StepValue() { return GAME_VAR(int32_t, 0x18C40EB8); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
