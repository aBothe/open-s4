/* resources/logos/ShadeTable.cpp - see ShadeTable.hpp.
 *
 * The DLL computes each shaded channel with x87 (fild, fmul by a float constant, _ftol). The product of a small integer
 * and a float is exact in double, so truncating it here gives the same result. */
#include "resources/logos/ShadeTable.hpp"

namespace resources::logos {

namespace {

constexpr float kHalf = 0.5f;          /* 0x100190A4 (and its negative at 0x100190A8) */
constexpr float kLightShade = 0.85f;   /* 0x1001908C */
constexpr float kMiddleShade = 0.7f;   /* 0x10019094 */
constexpr float kDarkShade = 0.45f;    /* 0x1001909C */

int32_t Scale(int32_t channel, float factor)
{
    return static_cast<int32_t>(static_cast<double>(channel) * static_cast<double>(factor));
}

}

/* the channels, already reduced to the format's widths, as one pixel; alpha is in place (its high nibble) */
uint16_t ShadeTable::Pack(int32_t alpha, int32_t red, int32_t green, int32_t blue) const
{
    switch (m_format) {
    case ShadeFormat::Rgb565:
        return static_cast<uint16_t>((((red << 6) + green) << 5) + blue);
    case ShadeFormat::Rgb555:
        return static_cast<uint16_t>((((red << 5) + green) << 5) + blue);
    default:
        return static_cast<uint16_t>((((((alpha & 0xF0) + red) << 4) + green) << 4) + blue);
    }
}

void ShadeTable::Build(const LogoPalette &palette)
{
    const int redShift = m_format == ShadeFormat::Argb4444 ? 4 : 3;
    const int greenShift = m_format == ShadeFormat::Argb4444 ? 4 : m_format == ShadeFormat::Rgb565 ? 2 : 3;
    for (int32_t i = 0; i < LogoPalette::kColorCount; i++) {
        const int32_t alpha = palette.Alpha(i);
        const int32_t red = palette.Red(i) >> redShift;
        const int32_t green = palette.Green(i) >> greenShift;
        const int32_t blue = palette.Blue(i) >> redShift;
        const auto shaded = [&](float factor) {
            return Pack(alpha, Scale(red, factor), Scale(green, factor), Scale(blue, factor));
        };
        m_banks[0][0][i] = Pack(alpha, red, green, blue);
        if (m_isHalved) {
            m_banks[1][0][i] = shaded(kHalf);
        } else {
            m_banks[1][0][i] = shaded(kLightShade);
            m_banks[2][0][i] = shaded(kMiddleShade);
            m_banks[3][0][i] = shaded(kDarkShade);
        }
    }
}

void ShadeTable::Write(OutputFile &tableFile, OutputFile *indexFile, uint32_t &offset) const
{
    if (indexFile != nullptr)
        indexFile->Write(&offset, sizeof(offset));
    const int32_t writtenBanks = m_isHalved ? 2 : kBankCount;
    for (int32_t bank = 0; bank < writtenBanks; bank++) {
        tableFile.Write(m_banks[bank][0], sizeof(m_banks[bank][0]));
        if (indexFile != nullptr)
            offset += sizeof(m_banks[bank][0]);
    }
}

}
