/* ScaledCursor.cpp - see ScaledCursor.hpp. */
#include "engine/gfxengine/opengl/ScaledCursor.hpp"
#include <stdint.h>
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

namespace engine::gfxengine::opengl {

namespace {

constexpr int kDesignSize = 32;  /* a cursor on the game's own screen */
constexpr int kMaximumSize = 256;
constexpr int kKept = 128;       /* 36 shapes at the menu's and the mission's scale */

struct Kept {
    HCURSOR source;
    SIZE size;
    HCURSOR scaled;
};

/* a premultiplied pixel of the monochrome cursor: rows of the AND mask, below them rows of the XOR mask */
uint32_t Pixel(const uint32_t *masks, int width, int height, int x, int y)
{
    if (x < 0 || y < 0 || x >= width || y >= height)
        return 0;
    const bool andBit = (masks[y * width + x] & 0xFFFFFF) != 0;
    const bool xorBit = (masks[(y + height) * width + x] & 0xFFFFFF) != 0;
    if (andBit) /* transparent; an inverting pixel is shown black, a copy with alpha cannot invert */
        return xorBit ? 0xFF000000u : 0;
    return xorBit ? 0xFFFFFFFFu : 0xFF000000u;
}

/* between two premultiplied pixels, `weight` of 256 */
uint32_t Mix(uint32_t first, uint32_t second, uint32_t weight)
{
    uint32_t result = 0;
    for (int shift = 0; shift < 32; shift += 8)
        result |= ((((first >> shift) & 0xFF) * (256 - weight) + ((second >> shift) & 0xFF) * weight) >> 8) << shift;
    return result;
}

} /* namespace */

HCURSOR ScaledCursor::For(HCURSOR cursor)
{
    current = cursor;
    if (cursor == NULL || !VirtualScreen::Enabled())
        return cursor;
    const RECT picture = VirtualScreen::Picture();
    /* stretched like the picture */
    SIZE size = {MulDiv(kDesignSize, picture.right - picture.left, static_cast<int>(VirtualScreen::Width())),
                 MulDiv(kDesignSize, picture.bottom - picture.top, static_cast<int>(VirtualScreen::Height()))};
    if (size.cx > kMaximumSize)
        size.cx = kMaximumSize;
    if (size.cy > kMaximumSize)
        size.cy = kMaximumSize;

    static Kept kept[kKept];
    static int count = 0;
    for (int i = 0; i < count; ++i)
        if (kept[i].source == cursor && kept[i].size.cx == size.cx && kept[i].size.cy == size.cy)
            return kept[i].scaled;
    if (count == kKept) /* more scales than a run has: the cursor stays small */
        return cursor;
    const HCURSOR scaled = Scale(cursor, size.cx, size.cy);
    if (scaled == NULL)
        return cursor;
    kept[count++] = {cursor, size, scaled};
    return scaled;
}

void ScaledCursor::Refresh(HWND window)
{
    if (current == NULL)
        return;
    const HCURSOR shown = For(current);
    SetClassLongA(window, GCL_HCURSOR, reinterpret_cast<LONG>(shown));
    ::SetCursor(shown);
}

HCURSOR ScaledCursor::Scale(HCURSOR cursor, int width, int height)
{
    ICONINFO icon;
    if (!GetIconInfo(cursor, &icon))
        return NULL;
    HCURSOR result = NULL;
    BITMAP mask;
    /* the engine's cursors are monochrome: no colour bitmap, the mask of double height */
    if (icon.hbmColor == NULL && GetObjectA(icon.hbmMask, sizeof mask, &mask) != 0 && mask.bmWidth <= kMaximumSize
        && mask.bmHeight <= 2 * kMaximumSize) {
        const int sourceWidth = mask.bmWidth, sourceHeight = mask.bmHeight / 2;
        BITMAPINFO info = {};
        info.bmiHeader.biSize = sizeof info.bmiHeader;
        info.bmiHeader.biWidth = sourceWidth;
        info.bmiHeader.biHeight = -mask.bmHeight; /* top down */
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        static uint32_t masks[2 * kMaximumSize * kMaximumSize];
        const HDC screen = GetDC(NULL);
        const bool read = GetDIBits(screen, icon.hbmMask, 0, mask.bmHeight, masks, &info, DIB_RGB_COLORS) != 0;

        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;
        void *bits = NULL;
        const HBITMAP colour = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, NULL, 0);
        ReleaseDC(NULL, screen);
        const HBITMAP unused = CreateBitmap(width, height, 1, 1, NULL); /* the alpha channel decides */
        if (read && colour != NULL && unused != NULL) {
            uint32_t *out = static_cast<uint32_t *>(bits);
            for (int y = 0; y < height; ++y) {
                /* the source position of this pixel's middle, in 1/256 */
                const int v = (2 * y + 1) * sourceHeight * 128 / height - 128;
                for (int x = 0; x < width; ++x) {
                    const int u = (2 * x + 1) * sourceWidth * 128 / width - 128;
                    const int left = u >> 8, top = v >> 8;
                    const uint32_t upper = Mix(Pixel(masks, sourceWidth, sourceHeight, left, top),
                                               Pixel(masks, sourceWidth, sourceHeight, left + 1, top), u & 0xFF);
                    const uint32_t lower = Mix(Pixel(masks, sourceWidth, sourceHeight, left, top + 1),
                                               Pixel(masks, sourceWidth, sourceHeight, left + 1, top + 1), u & 0xFF);
                    uint32_t pixel = Mix(upper, lower, v & 0xFF);
                    /* cursor bitmaps with alpha are not premultiplied */
                    const uint32_t alpha = pixel >> 24;
                    if (alpha != 0) {
                        const uint32_t grey = (pixel & 0xFF) * 255 / alpha;
                        pixel = alpha << 24 | grey << 16 | grey << 8 | grey;
                    }
                    out[y * width + x] = pixel;
                }
            }
            ICONINFO scaled = {};
            scaled.fIcon = FALSE;
            scaled.xHotspot = MulDiv(icon.xHotspot, width, sourceWidth);
            scaled.yHotspot = MulDiv(icon.yHotspot, height, sourceHeight);
            scaled.hbmMask = unused;
            scaled.hbmColor = colour;
            result = reinterpret_cast<HCURSOR>(CreateIconIndirect(&scaled));
        }
        if (colour != NULL)
            DeleteObject(colour);
        if (unused != NULL)
            DeleteObject(unused);
    }
    if (icon.hbmColor != NULL)
        DeleteObject(icon.hbmColor);
    DeleteObject(icon.hbmMask);
    return result;
}

} // namespace engine::gfxengine::opengl
