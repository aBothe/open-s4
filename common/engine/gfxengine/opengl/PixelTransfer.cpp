/* PixelTransfer.cpp - see PixelTransfer.hpp. */
#include "engine/gfxengine/opengl/PixelTransfer.hpp"

namespace engine::gfxengine::opengl {

namespace {

/* every 16 bit value as 32 bit, the high bits of a channel repeated; filled at its first use */
const uint32_t *Table(bool is555)
{
    static uint32_t *tables[2];
    uint32_t *&table = tables[is555 ? 1 : 0];
    if (table == nullptr) {
        table = new uint32_t[0x10000];
        for (uint32_t p = 0; p < 0x10000; ++p) {
            const uint32_t r = (p >> (is555 ? 10 : 11)) & 0x1F, b = p & 0x1F;
            const uint32_t g = is555 ? (p >> 5) & 0x1F : (p >> 5) & 0x3F;
            const uint32_t green = is555 ? (g << 3 | g >> 2) : (g << 2 | g >> 4);
            table[p] = 0xFF000000u | (r << 3 | r >> 2) << 16 | green << 8 | (b << 3 | b >> 2);
        }
    }
    return table;
}

} /* namespace */

const uint32_t *PixelTransfer::Widen(const uint16_t *source, uint32_t rowPixels, uint32_t width, uint32_t height,
                                     bool is555)
{
    static uint32_t *buffer = nullptr;
    static uint32_t capacity = 0;
    if (width * height > capacity) {
        delete[] buffer;
        capacity = width * height;
        buffer = new uint32_t[capacity];
    }
    const uint32_t *table = Table(is555);
    uint32_t *out = buffer;
    for (uint32_t y = 0; y < height; ++y, source += rowPixels)
        for (uint32_t x = 0; x < width; ++x)
            *out++ = table[source[x]];
    return buffer;
}

} // namespace engine::gfxengine::opengl
