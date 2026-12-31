/* ToolPalette.cpp - 0x411620. */
#include "tools/ToolPalette.hpp"

namespace editor {
namespace tools {

namespace {

struct PaletteColor {
    uint8_t index;
    uint8_t first;
    uint8_t second;
    uint8_t third;
};

/* the byte stores of 0x411620 */
constexpr PaletteColor kColors[] = {
    {0, 0x00, 0x55, 0x6E},
    {1, 0x00, 0x4C, 0x65},
    {2, 0x00, 0x43, 0x5C},
    {3, 0x00, 0x3A, 0x53},
    {4, 0x00, 0x31, 0x4A},
    {5, 0x00, 0x28, 0x41},
    {6, 0x00, 0x1F, 0x36},
    {7, 0x00, 0x16, 0x2F},
    {8, 0x64, 0x5A, 0x32},
    {16, 0x00, 0x64, 0x00},
    {17, 0x0A, 0x50, 0x0A},
    {18, 0x1E, 0x64, 0x46},
    {20, 0x32, 0x50, 0x00},
    {21, 0x1E, 0x50, 0x00},
    {23, 0x14, 0x46, 0x28},
    {24, 0x28, 0x50, 0x14},
    {25, 0x3C, 0x64, 0x1E},
    {28, 0x62, 0x5A, 0x5A},
    {29, 0x46, 0x3C, 0x3C},
    {32, 0x28, 0x28, 0x1E},
    {33, 0x14, 0x3C, 0x14},
    {35, 0x41, 0x46, 0x41},
    {48, 0x64, 0x5A, 0x32},
    {64, 0x64, 0x46, 0x00},
    {65, 0x50, 0x46, 0x00},
    {80, 0x3C, 0x00, 0x00},
    {81, 0x28, 0x32, 0x00},
    {96, 0x32, 0x46, 0x64},
    {97, 0x32, 0x50, 0x64},
    {98, 0x3C, 0x46, 0x64},
    {99, 0x32, 0x32, 0x64},
    {128, 0x58, 0x5C, 0x62},
    {129, 0x4C, 0x50, 0x52},
    {144, 0x28, 0x19, 0x37},
    {145, 0x1E, 0x2D, 0x32},
};

/* 0x445BF0: the float that scales a byte to 0 to 31; the product is exact in double precision, and the original cuts
 * off the fraction */
constexpr float kScale = 0.12156862765550613f;

inline uint32_t Scaled(uint8_t part) {
    return static_cast<uint8_t>(static_cast<int32_t>(static_cast<double>(part) * static_cast<double>(kScale)));
}

} // namespace

ToolPalette *ToolPalette::Construct() {
    for (const PaletteColor &color : kColors) {
        parts[color.index][0] = color.first;
        parts[color.index][1] = color.second;
        parts[color.index][2] = color.third;
    }
    for (int32_t index = 0; index < 256; ++index) {
        uint32_t word = (((Scaled(parts[index][0]) << 5) + Scaled(parts[index][1])) << 5) + Scaled(parts[index][2]);
        colors[index] = static_cast<uint16_t>(word);
    }
    return this;
}

ToolPalette *CC_THISCALL S4R_ToolPalette_Construct(ToolPalette *self) { return self->Construct(); }

} // namespace tools
} // namespace editor
