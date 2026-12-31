/*
 * PlayerShadeTable.cpp - see PlayerShadeTable.hpp. Some factors of the original are negative; the signs cancel in the
 * subtractions.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/PlayerShadeTable.hpp"
#include "engine/gfxengine/DdBltFx.hpp"

namespace engine::gfxengine {

namespace {

/* the next darker component: minus 8, not below 0 (signed) */
inline int32_t Darker(int32_t value)
{
    const int32_t result = int32_t(uint32_t(value) - 8u);
    return result < 0 ? 0 : result;
}

} /* namespace */

void PlayerShadeTable::SetColor(int32_t player, PlayerColor color, ShadeFormat format)
{
    if (format != ShadeFormat::Rgb565 && format != ShadeFormat::Rgb555 && format != ShadeFormat::Argb4444)
        return;

    uint16_t *row = shades[0] + player * kShades;
    int32_t red = int32_t(color.red);
    int32_t green = int32_t(color.green);
    int32_t blue = int32_t(color.blue);

    for (int shade = kShades - 1; shade >= 0; --shade) {
        uint32_t pixel;
        if (format == ShadeFormat::Argb4444) {
            const uint32_t r = DdBltFx::ScaleChannel(red, -15.0f / 255.0f);    /* 0x18C33864 */
            const uint32_t g = DdBltFx::ScaleChannel(green, -15.0f / 255.0f);
            const uint32_t b = DdBltFx::ScaleChannel(blue, -15.0f / 255.0f);
            pixel = ((((0xF0u - r) << 4) - g) << 4) - b;
        } else {
            const bool is555 = format == ShadeFormat::Rgb555;
            const uint32_t r = DdBltFx::ScaleChannel(red, -31.0f / 255.0f);    /* 0x18C337A4 */
            const uint32_t g = DdBltFx::ScaleChannel(green, is555 ? -31.0f / 255.0f
                                                                   : -63.0f / 255.0f); /* 0x18C337A0 */
            const uint32_t b = DdBltFx::ScaleChannel(blue, 31.0f / 255.0f);    /* 0x18C331A4 */
            pixel = b - (((r << (is555 ? 5 : 6)) + g) << 5);
        }
        row[shade] = uint16_t(pixel);
        red = Darker(red);
        green = Darker(green);
        blue = Darker(blue);
    }
}

} /* namespace engine::gfxengine */
