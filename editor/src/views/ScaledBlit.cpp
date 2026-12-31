/* ScaledBlit.cpp - see ScaledBlit.hpp. The source position of a column or row is a 32 bit value with the whole part in
 * the low 16 bits and the fraction in the high 16 bits; the step is added with the carry going back into the low end. */
#include "views/ScaledBlit.hpp"

#include "Original.hpp"

namespace editor {
namespace views {

namespace {

constexpr uint16_t kTransparentPixel = 0x1F; /* the word at 0x448554 */
/* 0x48EB54 and 0x48EC1C: grey level to 555 and 565 pixel, filled by 0x428D10 */
constexpr uintptr_t kGrey555Table = 0x48EB54;
constexpr uintptr_t kGrey565Table = 0x48EC1C;
constexpr int32_t kUse555Offset = 5;

uint32_t RotateHalves(int32_t value) {
    uint32_t bits = static_cast<uint32_t>(value);
    return (bits << 16) | (bits >> 16);
}

uint32_t AddWithEndAroundCarry(uint32_t position, uint32_t step) {
    uint32_t sum = position + step;
    return sum + (sum < position ? 1u : 0u);
}

/* imul / idiv: the 64 bit product is small enough to be exact in a double, and the quotient truncates toward zero */
int32_t ScaledClip(int32_t clipped, int32_t scale, int32_t divisor) {
    return static_cast<int32_t>(static_cast<double>(clipped) * scale / divisor);
}

template <class Convert> void Blit(const BlitRequest &request, Convert convert) {
    int32_t width = request.destinationWidth;
    int32_t height = request.destinationHeight;
    const int32_t destinationPitchBytes = request.destinationPitch * 2;
    const int32_t sourcePitchBytes = request.sourcePitch * 2;
    const int32_t fixedWidth = static_cast<int32_t>(static_cast<uint32_t>(request.sourceWidth) << 16);
    const int32_t fixedHeight = static_cast<int32_t>(static_cast<uint32_t>(request.sourceHeight) << 16);
    int32_t remainingWidth = fixedWidth;
    int32_t remainingHeight = fixedHeight;
    /* without clipping the first column starts with the source width as its fraction */
    uint32_t firstColumn = static_cast<uint32_t>(fixedWidth);
    uint32_t row = 0;
    int32_t x = request.destinationX;
    int32_t y = request.destinationY;

    if (x - request.clipLeft < 0) {
        int32_t clipped = request.clipLeft - x;
        width -= clipped;
        if (width <= 0)
            return;
        int32_t skipped = ScaledClip(clipped, fixedWidth, request.destinationWidth);
        remainingWidth -= skipped;
        firstColumn = RotateHalves(skipped);
        x = request.clipLeft;
    }
    int32_t over = x + width - request.clipRight;
    if (over > 0) {
        width -= over;
        if (width <= 0)
            return;
        remainingWidth -= ScaledClip(over, fixedWidth, request.destinationWidth);
    }
    if (y - request.clipTop < 0) {
        int32_t clipped = request.clipTop - y;
        height -= clipped;
        if (height <= 0)
            return;
        int32_t skipped = ScaledClip(clipped, fixedHeight, request.destinationHeight);
        remainingHeight -= skipped;
        row = RotateHalves(skipped);
        y = request.clipTop;
    }
    over = y + height - request.clipBottom;
    if (over > 0) {
        height -= over;
        if (height <= 0)
            return;
        remainingHeight -= ScaledClip(over, fixedHeight, request.destinationHeight);
    }

    uint8_t *out = request.destination + (y * destinationPitchBytes + x + x);
    const uint32_t columnStep = RotateHalves(remainingWidth / width);
    const uint32_t rowStep = RotateHalves(remainingHeight / height);
    const int32_t rowSkip = destinationPitchBytes - width - width;

    int32_t rows = height;
    do {
        const uint8_t *in = request.source + static_cast<int32_t>(row & 0xFFFF) * sourcePitchBytes;
        uint32_t column = firstColumn;
        int32_t columns = width;
        do {
            uint16_t pixel = *reinterpret_cast<const uint16_t *>(in + static_cast<int16_t>(column) * 2);
            *reinterpret_cast<uint16_t *>(out) = convert(pixel);
            out += 2;
            column = AddWithEndAroundCarry(column, columnStep);
        } while (--columns > 0);
        row = AddWithEndAroundCarry(row, rowStep);
        out += rowSkip;
    } while (--rows > 0);
}

uint16_t Grey(uintptr_t table, uint32_t level) { return (&OriginalGlobal<uint16_t>(table))[level]; }

bool Uses555(const void *self) { return static_cast<const uint8_t *>(self)[kUse555Offset] != 0; }

} // namespace

void CC_THISCALL S4R_BlitCopy(void *, BlitRequest request) {
    Blit(request, [](uint16_t pixel) -> uint16_t { return pixel; });
}

void CC_THISCALL S4R_BlitGrey555(void *, BlitRequest request) {
    Blit(request, [](uint16_t pixel) -> uint16_t {
        if (pixel == kTransparentPixel)
            return pixel;
        /* bug of the original kept: the red mask is 0x7C0, not 0x7C00 */
        return Grey(kGrey555Table, (pixel & 0x1F) + ((pixel & 0x3E0) >> 5) + ((pixel & 0x7C0) >> 10));
    });
}

void CC_THISCALL S4R_BlitGrey565(void *, BlitRequest request) {
    Blit(request, [](uint16_t pixel) -> uint16_t {
        if (pixel == kTransparentPixel)
            return pixel;
        return Grey(kGrey565Table, (pixel & 0x1F) + ((pixel & 0x7E0) >> 6) + ((pixel & 0xF800) >> 11));
    });
}

void CC_THISCALL S4R_Blit4444(void *self, BlitRequest request) {
    if (Uses555(self)) {
        Blit(request, [](uint16_t pixel) -> uint16_t {
            if (pixel == kTransparentPixel)
                return pixel;
            return static_cast<uint16_t>(((pixel & 0xF) << 1) + ((pixel & 0xF0) << 2) + ((pixel & 0xF00) << 3));
        });
    } else {
        Blit(request, [](uint16_t pixel) -> uint16_t {
            if (pixel == kTransparentPixel)
                return pixel;
            return static_cast<uint16_t>(((pixel & 0xF) << 1) + ((pixel & 0xF0) << 3) + ((pixel & 0xF00) << 4));
        });
    }
}

void CC_THISCALL S4R_Blit4444Grey(void *self, BlitRequest request) {
    const uintptr_t table = Uses555(self) ? kGrey555Table : kGrey565Table;
    Blit(request, [table](uint16_t pixel) -> uint16_t {
        if (pixel == kTransparentPixel)
            return pixel;
        return Grey(table, ((pixel & 0xF) << 1) + ((pixel & 0xF0) >> 3) + ((pixel & 0xF00) >> 7));
    });
}

} // namespace views
} // namespace editor
