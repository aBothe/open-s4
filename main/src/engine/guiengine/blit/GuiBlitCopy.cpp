/* GuiBlitCopy.cpp - CopyWordRows (0x188010B0) of GuiEngine2.dll, transcribed from the listing. The original stores its arguments and
 * the running row pointers in scratch globals; here they are parameters and locals (nothing else in the DLL reads them).
 *
 *   0x188010B0: push ebp / mov ebp,esp; args: +8 srcBase, +0C srcStride, +10 srcX, +14 srcRow, +18 width, +1C height,
 *   +20 dstBase, +24 dstStride, +28 dstX, +2C dstRow. pushal; esi = srcBase + srcRow * srcStride + 2 * srcX;
 *   edi = dstBase + dstRow * dstStride + 2 * dstX. Row loop (0x18801159): copy `width` words (16-word blocks of four 8-byte
 *   moves, then 8-word blocks of two 8-byte moves, then single words; a width <= 0 copies nothing); then
 *   esi += srcStride, edi += dstStride; `dec height; jg` (signed), so at least one row runs.
 */
#include "engine/guiengine/blit/GuiBlitCopy.hpp"

namespace engine::guiengine::blit {

namespace {

/* one 8-byte block: both dwords are read before either is written (0x18801170 .. 0x18801183 of the listing) */
void CopyEightBytes(uint8_t *src, uint8_t *dst)
{
    uint32_t first;
    uint32_t second;
    __builtin_memcpy(&first, src, sizeof first);
    __builtin_memcpy(&second, src + 4, sizeof second);
    __builtin_memcpy(dst, &first, sizeof first);
    __builtin_memcpy(dst + 4, &second, sizeof second);
}

/* one row of `count` words; the block order is the original's (a 16-word block, then 8-word blocks, then single words) */
void CopyRowWords(uint8_t *src, uint8_t *dst, int32_t count)
{
    while (count >= 16) {
        for (int32_t block = 0; block < 4; ++block) {
            CopyEightBytes(src, dst);
            src += 8;
            dst += 8;
        }
        count -= 16;
    }
    while (count >= 8) {
        CopyEightBytes(src, dst);
        CopyEightBytes(src + 8, dst + 8);
        src += 16;
        dst += 16;
        count -= 8;
    }
    while (count > 0) {
        uint16_t word;
        __builtin_memcpy(&word, src, sizeof word);
        __builtin_memcpy(dst, &word, sizeof word);
        src += 2;
        dst += 2;
        --count;
    }
}

} /* namespace */

/* 0x188010B0 (cdecl, 10 arguments, ret 0) */
void GuiBlitCopy::CopyWordRows(int32_t srcBase, int32_t srcStride, int32_t srcX, int32_t srcRow, int32_t width, int32_t height,
                               int32_t dstBase, int32_t dstStride, int32_t dstX, int32_t dstRow)
{
    uint8_t *src = reinterpret_cast<uint8_t *>(uintptr_t(uint32_t(srcBase) + uint32_t(srcRow) * uint32_t(srcStride) + uint32_t(srcX) * 2u));
    uint8_t *dst = reinterpret_cast<uint8_t *>(uintptr_t(uint32_t(dstBase) + uint32_t(dstRow) * uint32_t(dstStride) + uint32_t(dstX) * 2u));
    int32_t rowsLeft = height;
    do {
        CopyRowWords(src, dst, width);
        src += srcStride;
        dst += dstStride;
    } while (--rowsLeft > 0);
}

} /* namespace engine::guiengine::blit */
