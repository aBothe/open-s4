/* GuiBlitZeroRle.cpp - Decode (0x18801260) of GuiEngine2.dll, transcribed from the listing. It has the register state of
 * GuiBlitA::RlePalette (0x18801670): esi = stream, edi = row, edx = index of the last written pixel (starts at -1), ecx = pixels left
 * in the row (starts at width), ebp = palette. The original stores its arguments in scratch globals; here they are locals.
 *
 * The three control paths, as the listing has them:
 *   al > 1  (0x188012BC): edx++, write palette[al], ecx--; at ecx == 0 the next row starts.
 *   al == 0 (0x188012DA): n = next byte. n <= ecx: write n zeros after edx, ecx -= n, and the next row starts when ecx <= 0.
 *           n > ecx (0x188012EB): the rest of the row is zeroed, the next row starts (edx = -1, ecx = width), the remaining
 *           n - rest zeros go to its start (0x188013DD) with the same ecx and edx bookkeeping. The remaining run is not
 *           wrapped again: if it is longer than the row, it is written on linearly and ecx goes negative.
 *   al == 1 (0x18801582): n = the byte (not consumed yet). n == 0: the rest of the row is zeroed (ecx > 0) and decoding ends.
 *           n > 0: n zeros after edx, no wrap; ecx -= n; the next row starts when ecx <= 0.
 * The next row: edi += stride, ecx = width, edx = -1. The original returns with eax = the stride argument (not ported).
 */
#include "engine/guiengine/blit/GuiBlitZeroRle.hpp"

namespace engine::guiengine::blit {

namespace {

/* `count` zero pixels, from pixel index `first` on, in the row at `row` */
void ZeroPixels(uint8_t *row, int32_t first, int32_t count)
{
    for (int32_t offset = 0; offset < count; ++offset)
        *reinterpret_cast<uint16_t *>(row + (first + offset) * 2) = 0;
}

} /* namespace */

/* 0x18801260 (cdecl, 6 arguments, ret 0) */
void GuiBlitZeroRle::Decode(int32_t palette, const uint8_t *src, uint16_t *dst, int32_t stride, int32_t width, int32_t arg5)
{
    (void)arg5; /* stored by the original, never read */
    const uint16_t *paletteWords = reinterpret_cast<const uint16_t *>(uintptr_t(palette));
    const uint8_t *stream = src;
    uint8_t *row = reinterpret_cast<uint8_t *>(dst);
    int32_t pixelsLeft = width;
    int32_t lastWritten = -1;

    for (;;) {
        const uint8_t control = *stream++;
        if (control > 1) {
            ++lastWritten;
            *reinterpret_cast<uint16_t *>(row + lastWritten * 2) = paletteWords[control];
            if (--pixelsLeft == 0) {
                row += stride;
                pixelsLeft = width;
                lastWritten = -1;
            }
            continue;
        }
        if (control == 0) {
            const uint8_t count = *stream++;
            if (uint32_t(count) <= uint32_t(pixelsLeft)) {
                ZeroPixels(row, lastWritten + 1, count);
                lastWritten += count;
                pixelsLeft -= count;
                if (pixelsLeft <= 0) {
                    row += stride;
                    pixelsLeft = width;
                    lastWritten = -1;
                }
                continue;
            }
            /* the run passes the row end: zero the rest of the row, then the rest of the run at the start of the next row */
            const int32_t rest = int32_t(count) - pixelsLeft;
            ZeroPixels(row, lastWritten + 1, pixelsLeft);
            row += stride;
            pixelsLeft = width;
            lastWritten = -1;
            ZeroPixels(row, 0, rest);
            pixelsLeft -= rest;
            lastWritten = rest - 1;
            if (pixelsLeft <= 0) {
                row += stride;
                pixelsLeft = width;
                lastWritten = -1;
            }
            continue;
        }
        /* control == 1: a count of 0 ends the decoding (0x188014B9) */
        const uint8_t count = *stream;
        if (count == 0) {
            if (pixelsLeft > 0)
                ZeroPixels(row, lastWritten + 1, pixelsLeft);
            return;
        }
        ++stream;
        ZeroPixels(row, lastWritten + 1, count);
        lastWritten += count;
        pixelsLeft -= count;
        if (pixelsLeft <= 0) {
            row += stride;
            pixelsLeft = width;
            lastWritten = -1;
        }
    }
}

} /* namespace engine::guiengine::blit */
