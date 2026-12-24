/*
 * PixelShade.cpp - the row scaler of GfxEngine.dll at 0x18C22F30, rebuilt (its MMX loop is written as 16-bit integers).
 *
 * Original (cdecl; arg1 = pointer to the source pointer, arg2 = factor; esi, edi, ebx, ebp are saved):
 *   factor > 0xE6 (signed): return, nothing written.
 *   factor <= 0: fill 0x80 dwords at 0x18C7591C with 0xFFFFFFFF, *arg1 = 0x18C7591C.
 *   otherwise: mm3 = factor in every 16-bit lane (factor < 0x10000), then 64 steps of 4 pixels:
 *     565 (0x18C39024 == 2, masks 0x1F, 0x07E0, 0xF800, 0x3F at 0x18C33820):
 *       c = p & 0x1F; a = (p >> 5) & 0x3F; b = p >> 11
 *       out = ((c * f) >> 8) | (((b * f) << 3) & 0xF800) | (((a * f) >> 3) & 0x07E0)
 *     555 (other formats, masks 0x1F, 0x03E0, 0x7C00 at 0x18C33840):
 *       c = p & 0x1F; a = (p >> 5) & 0x1F; b = p >> 10
 *       out = ((c * f) >> 8) | (((b * f) << 2) & 0x7C00) | (((a * f) >> 3) & 0x03E0)
 *   *arg1 = 0x18C7591C. Each lane product is 16 bits (pmullw), so the products are truncated to 16 bits first.
 * The scratch globals of the original (0x18C7671C, 0x18C76730, 0x18C74A3C for 565; 0x18C74C58, 0x18C76314, 0x18C74238
 * for 555) are written as the original writes them.
 */
#include "engine/gfxengine/PixelShade.hpp"
#include "engine/gfxengine/GfxPixelState.hpp"

namespace engine::gfxengine {

/* 0x18C22F30 (rebuilt): cdecl, two stack arguments */
void PixelShade::Scale(uint16_t **source, int32_t factor)
{
    uint16_t *const out = reinterpret_cast<uint16_t *>(uintptr_t(0x18C7591C));
    if (factor > 0xE6)
        return;
    if (factor <= 0) {
        uint32_t *words = reinterpret_cast<uint32_t *>(out);
        for (int i = 0; i < 0x80; i++)
            words[i] = 0xFFFFFFFFu;
        *source = out;
        return;
    }

    const uint32_t f = static_cast<uint32_t>(factor);
    uint16_t *const in = *source;
    const bool format565 = GfxPixelState::ColourClass() == 2;
    if (format565) {
        GAME_VAR(uint32_t, 0x18C7671C) = static_cast<uint32_t>(uintptr_t(in));
        GAME_VAR(uint32_t, 0x18C76730) = static_cast<uint32_t>(uintptr_t(out));
        GAME_VAR(uint32_t, 0x18C74A3C) = f;
    } else {
        GAME_VAR(uint32_t, 0x18C74C58) = static_cast<uint32_t>(uintptr_t(in));
        GAME_VAR(uint32_t, 0x18C76314) = static_cast<uint32_t>(uintptr_t(out));
        GAME_VAR(uint32_t, 0x18C74238) = f;
    }

    /* 256 pixels, read before written (the source may be the buffer itself) */
    for (int i = 0; i < 256; i++) {
        const uint32_t p = in[i];
        const uint32_t c = p & 0x1F;
        const uint16_t cScaled = static_cast<uint16_t>(static_cast<uint16_t>(c * f) >> 8);
        uint16_t bScaled;
        uint16_t aScaled;
        if (format565) {
            const uint32_t a = (p >> 5) & 0x3F;
            const uint32_t b = p >> 11;
            bScaled = static_cast<uint16_t>(static_cast<uint16_t>(static_cast<uint16_t>(b * f) << 3) & 0xF800);
            aScaled = static_cast<uint16_t>(static_cast<uint16_t>(static_cast<uint16_t>(a * f) >> 3) & 0x07E0);
        } else {
            const uint32_t a = (p >> 5) & 0x1F;
            const uint32_t b = p >> 10;
            bScaled = static_cast<uint16_t>(static_cast<uint16_t>(static_cast<uint16_t>(b * f) << 2) & 0x7C00);
            aScaled = static_cast<uint16_t>(static_cast<uint16_t>(static_cast<uint16_t>(a * f) >> 3) & 0x03E0);
        }
        out[i] = static_cast<uint16_t>(cScaled | bScaled | aScaled);
    }
    *source = out;
}

} // namespace engine::gfxengine
