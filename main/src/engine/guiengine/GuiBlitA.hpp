/* GuiBlitA.hpp - the three 16-bit RLE blitters of GuiEngine2 (0x18801670, 0x18801810, 0x188019F0; cdecl, six stack arguments,
 * no stack cleanup by the callee). The bodies are naked inline asm (GuiBlitA.cpp), so the arguments are read from the stack
 * exactly as the original reads them. */
#ifndef S4R_GUI_GUIBLITA_HPP
#define S4R_GUI_GUIBLITA_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

class GuiBlitA {
public:
    /* 0x18801670: RLE copy of palette words. Arguments: palette (256 words, indexed by the control byte), the run stream,
     * the destination words, the row stride in bytes, the row width in pixels, arg5 (guess: a height or a count that the body
     * stores but never reads). */
    static void CC_CDECL RlePalette(int32_t palette, const uint8_t *src, uint16_t *dst, int32_t stride, int32_t width,
                                    int32_t arg5);
    /* 0x18801810: as RlePalette, each palette word is remapped through the 32-entry ramp table on R5, G5 and B5 (0x555 layout). */
    static void CC_CDECL RleRemapRgb555(int32_t palette, const uint8_t *src, uint16_t *dst, int32_t stride, int32_t width,
                                        int32_t arg5);
    /* 0x188019F0: as RlePalette, each palette word is remapped on R5 and B5 (32-entry ramp) and G6 (64-entry ramp) (0x565 layout). */
    static void CC_CDECL RleRemapRgb565(int32_t palette, const uint8_t *src, uint16_t *dst, int32_t stride, int32_t width,
                                        int32_t arg5);

    /* The argument stash of each blitter (the original stores its six arguments here at entry; the body never reads them back).
     * Index 0 = palette, 1 = source stream, 2 = destination, 3 = stride, 4 = width, 5 = arg5. */
    static int32_t &RlePaletteArg(uint32_t i)
    {
        static const uint32_t kAddr[6] = {0x1880B6D0, 0x1880B7B4, 0x1880B6A8, 0x1880B704, 0x1880B5DC, 0x1880B5D8};
        return GAME_VAR(int32_t, kAddr[i]);
    }
    static int32_t &RleRemapRgb555Arg(uint32_t i)
    {
        static const uint32_t kAddr[6] = {0x1880B618, 0x1880B6D8, 0x1880B700, 0x1880B610, 0x1880B58C, 0x1880B7B8};
        return GAME_VAR(int32_t, kAddr[i]);
    }
    static int32_t &RleRemapRgb565Arg(uint32_t i)
    {
        static const uint32_t kAddr[6] = {0x1880B600, 0x1880B6F0, 0x1880B5F8, 0x1880B5C8, 0x1880B5F0, 0x1880B5AC};
        return GAME_VAR(int32_t, kAddr[i]);
    }
};

} /* namespace engine::guiengine */

#endif
