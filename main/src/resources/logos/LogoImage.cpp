/* resources/logos/LogoImage.cpp - see LogoImage.hpp. */
#include "resources/logos/LogoImage.hpp"
#include "resources/logos/PngReader.hpp"

namespace resources::logos {

namespace {

constexpr float kFiveBitScale = 31.0f / 255.0f; /* 0x100190C0 */
constexpr uint8_t kRunOfZeros = 0;
constexpr uint8_t kRunOfOnes = 1;

}

/* 0x10003710 (thiscall, two arguments: the file name and the image; ret 8; returns the error) */
LogoError LogoImage::Load(const char *fileName)
{
    PngReader reader;
    if (!reader.Open(fileName))
        return LogoError::ImageMissing;
    if (!reader.ReadHeader())
        return LogoError::ImageUnreadable;
    const PngHeader &header = reader.Header();
    if (header.pixelDepth != 24 && header.pixelDepth != 8)
        return LogoError::PixelDepth;
    if (header.colorType != PngHeader::kColorPalette && header.colorType != PngHeader::kColorRgb)
        return LogoError::ColorType;
    if (header.channels != 1 && header.channels != 3)
        return LogoError::Channels;
    if (header.colorType == PngHeader::kColorPalette && header.paletteCount != PngHeader::kPaletteCapacity)
        return LogoError::PaletteSize;

    const uint32_t pixelCount = header.width * header.height;
    const uint32_t rowBytes = header.RowBytes();
    if (pixelCount == 0 || rowBytes == 0)
        return LogoError::ImageUnreadable;
    const uint64_t byteCount = static_cast<uint64_t>(rowBytes) * header.height;
    if (byteCount > 0x10000000u)
        return LogoError::OutOfMemory;
    uint8_t *pixels = static_cast<uint8_t *>(HeapAlloc(GetProcessHeap(), 0, static_cast<uint32_t>(byteCount)));
    if (pixels == nullptr)
        return LogoError::OutOfMemory;

    LogoError error = LogoError::None;
    if (!reader.ReadImage(pixels)) {
        error = LogoError::ImageUnreadable;
    } else if (header.width != kSize || header.height != kSize) {
        error = LogoError::ImageSize;
    } else {
        m_width = kSize;
        m_height = kSize;
        for (int32_t i = 0; i < kPixelCount; i++) {
            /* 0x10003AC0 (RGB) and 0x10003B10 (palette) */
            const uint8_t *color = header.pixelDepth == 24 ? pixels + i * 3 : header.palette[pixels[i]];
            m_planes[0][i] = color[0];
            m_planes[1][i] = color[1];
            m_planes[2][i] = color[2];
        }
        FindShape();
        if (m_right - m_left == 0 || m_bottom - m_top == 0)
            error = LogoError::EmptyShape;
    }
    HeapFree(GetProcessHeap(), 0, pixels);
    return error;
}

/* 0x10003BB0 (thiscall, one argument: the image; ret 4): the bounding box of the pixels that are not pure magenta. An
   image of magenta only keeps the start values, which pass the check of Load (bug of the original kept). */
void LogoImage::FindShape()
{
    m_left = 1000;
    m_top = 1000;
    m_right = 0;
    m_bottom = 0;
    for (int32_t y = 0; y < m_height; y++) {
        for (int32_t x = 0; x < m_width; x++) {
            const int32_t pixel = y * m_width + x;
            if (m_planes[0][pixel] == 0xFF && m_planes[1][pixel] == 0 && m_planes[2][pixel] == 0xFF)
                continue;
            if (x < m_left)
                m_left = x;
            if (x > m_right)
                m_right = x;
            if (y < m_top)
                m_top = y;
            if (y > m_bottom)
                m_bottom = y;
        }
    }
}

/* 0x10003CB0 (thiscall, two arguments: the image and the pixel count; ret 8): colours near magenta become magenta, then
   every channel is cut to five bits */
void LogoImage::ReduceColors()
{
    for (int32_t i = 0; i < kPixelCount; i++) {
        if (m_planes[0][i] > 200 && m_planes[1][i] < 110 && m_planes[2][i] > 200) {
            m_planes[0][i] = 0xFF;
            m_planes[1][i] = 0;
            m_planes[2][i] = 0xFF;
        }
        for (int channel = 0; channel < 3; channel++) {
            const int32_t fiveBits = static_cast<int32_t>(static_cast<double>(m_planes[channel][i]) *
                                                          static_cast<double>(kFiveBitScale));
            m_planes[channel][i] = static_cast<uint8_t>(fiveBits << 3);
        }
    }
}

ColorQuad LogoImage::PixelColor(int32_t pixel) const
{
    return {{m_planes[0][pixel], m_planes[1][pixel], m_planes[2][pixel], m_planes[3][pixel]}};
}

/* the indices make room for the palette's entries 0 to 2: paletteEntry (the transparent one) becomes index 0 */
void LogoImage::MoveTransparentIndex(uint8_t paletteEntry)
{
    for (int32_t i = 0; i < kPixelCount; i++) {
        uint8_t &index = m_indices[i];
        if (paletteEntry != 0) {
            if (index == 0)
                index = paletteEntry;
            else if (index == paletteEntry)
                index = 0;
        } else {
            index++;
        }
        if (index != 0)
            index++;
        if (index != 0 && index != 1)
            index++;
    }
}

/* 0x10003FC0 (thiscall, one argument: the image; ret 4): moves a shape smaller than 20 x 20 to the middle */
void LogoImage::CenterShape()
{
    const int32_t shapeWidth = m_right - m_left + 1;
    const int32_t shapeHeight = m_bottom - m_top + 1;
    if (shapeWidth == kSize && shapeHeight == kSize)
        return;
    uint8_t centered[kPixelCount + 1] = {};
    const int32_t targetLeft = kSize / 2 - (shapeWidth >> 1);
    const int32_t targetTop = kSize / 2 - (shapeHeight >> 1);
    for (int32_t x = 0; x < shapeWidth; x++)
        for (int32_t y = 0; y < shapeHeight; y++)
            centered[(targetTop + y) * kSize + targetLeft + x] = m_indices[(m_top + y) * kSize + m_left + x];
    __builtin_memcpy(m_indices, centered, sizeof(centered));
}

/* 0x100040B0 (thiscall, one argument: the image; ret 4): a border of one transparent pixel */
void LogoImage::AddBorder()
{
    uint8_t bordered[kBorderedSize * kBorderedSize + 1] = {};
    for (int32_t y = 0; y < kSize; y++)
        __builtin_memcpy(&bordered[(y + 1) * kBorderedSize + 1], &m_indices[y * kSize], kSize);
    __builtin_memcpy(m_indices, bordered, sizeof(bordered));
    m_width = kBorderedSize;
    m_height = kBorderedSize;
}

/* 0x100044A0 (thiscall, four arguments: the indices, the output, the width and the height; ret 0x10; returns the
   length). A run is closed at the end of a row only if its last pixel continues it (bug of the original kept), and the
   end marker overwrites the last byte written. */
uint32_t LogoImage::Encode(uint8_t (&encoded)[kEncodedCapacity]) const
{
    constexpr int kNoRun = 2;
    const int32_t width = m_width;
    const int32_t maximumRun = width > 0xFF ? 0xFF : width;
    const int32_t pixelCount = width * m_height;
    int state = kNoRun; /* kRunOfZeros, kRunOfOnes or kNoRun */
    int32_t run = 0;
    int32_t leftInRow = width;
    uint32_t length = 0;
    for (int32_t i = 0; i < pixelCount; i++) {
        const uint8_t index = m_indices[i];
        const int32_t before = leftInRow--;
        if (before == 0)
            leftInRow = width - 1;

        if (index == kRunOfZeros) {
            if (state == kRunOfZeros) {
                if (++run <= maximumRun)
                    continue;
                encoded[length++] = static_cast<uint8_t>(run - 1);
            } else if (state == kRunOfOnes) {
                encoded[length++] = static_cast<uint8_t>(run);
            }
            state = kRunOfZeros;
            run = 1;
            encoded[length++] = kRunOfZeros;
        } else if (index == kRunOfOnes) {
            if (state == kRunOfOnes) {
                if (++run > maximumRun) {
                    encoded[length++] = static_cast<uint8_t>(run - 1);
                    run = 1;
                    encoded[length++] = kRunOfOnes;
                }
                if (leftInRow == 0) {
                    encoded[length++] = static_cast<uint8_t>(run);
                    state = kNoRun;
                }
            } else {
                if (state == kRunOfZeros)
                    encoded[length++] = static_cast<uint8_t>(run);
                state = kRunOfOnes;
                encoded[length++] = kRunOfOnes;
                run = 1;
            }
        } else {
            if (state != kNoRun) {
                encoded[length++] = static_cast<uint8_t>(run);
                state = kNoRun;
            }
            encoded[length++] = index;
        }
    }
    encoded[length - 1] = 1;
    encoded[length] = 0;
    return length + 1;
}

}
