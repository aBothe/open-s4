/* resources/logos/PngReader.cpp - see PngReader.hpp. */
#include "resources/logos/PngReader.hpp"
#include "resources/logos/Inflater.hpp"

namespace resources::logos {

namespace {

constexpr uint32_t ChunkType(char a, char b, char c, char d)
{
    return (static_cast<uint32_t>(a) << 24) | (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(c) << 8) |
           static_cast<uint32_t>(d);
}

constexpr uint32_t kHeaderChunk = ChunkType('I', 'H', 'D', 'R');
constexpr uint32_t kPaletteChunk = ChunkType('P', 'L', 'T', 'E');
constexpr uint32_t kDataChunk = ChunkType('I', 'D', 'A', 'T');
constexpr uint32_t kEndChunk = ChunkType('I', 'E', 'N', 'D');
constexpr uint32_t kAncillaryBit = 0x20000000u; /* a lower case first letter */
constexpr uint32_t kMaximumBytes = 0x10000000u; /* larger files and images count as out of memory */

uint32_t BigEndian(const uint8_t *bytes)
{
    return (static_cast<uint32_t>(bytes[0]) << 24) | (static_cast<uint32_t>(bytes[1]) << 16) |
           (static_cast<uint32_t>(bytes[2]) << 8) | bytes[3];
}

/* the CRC-32 of the PNG chunks (not util::Crc32, which is the game's own variant) */
uint32_t ChunkChecksum(const uint8_t *bytes, uint32_t length)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

uint8_t *Allocate(uint32_t length)
{
    return static_cast<uint8_t *>(HeapAlloc(GetProcessHeap(), 0, length != 0 ? length : 1));
}

void Release(uint8_t *bytes)
{
    if (bytes != nullptr)
        HeapFree(GetProcessHeap(), 0, bytes);
}

uint8_t PaethPredictor(int left, int up, int upLeft)
{
    const int estimate = left + up - upLeft;
    const int fromLeft = estimate > left ? estimate - left : left - estimate;
    const int fromUp = estimate > up ? estimate - up : up - estimate;
    const int fromUpLeft = estimate > upLeft ? estimate - upLeft : upLeft - estimate;
    if (fromLeft <= fromUp && fromLeft <= fromUpLeft)
        return static_cast<uint8_t>(left);
    return static_cast<uint8_t>(fromUp <= fromUpLeft ? up : upLeft);
}

struct InterlacePass {
    uint32_t firstColumn, firstRow, columnStep, rowStep;
};

constexpr InterlacePass kAdam7[7] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4},
                                     {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};
constexpr InterlacePass kSinglePass = {0, 0, 1, 1};

uint32_t PassExtent(uint32_t size, uint32_t first, uint32_t step)
{
    return size > first ? (size - first + step - 1) / step : 0;
}

}

PngReader::~PngReader()
{
    Release(m_data);
}

bool PngReader::Open(const char *fileName)
{
    const HANDLE file = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    /* a file that cannot be read stays empty and fails as a damaged one */
    const DWORD size = GetFileSize(file, nullptr);
    if (size <= kMaximumBytes) {
        m_data = Allocate(size);
        DWORD read = 0;
        if (m_data != nullptr && ReadFile(file, m_data, size, &read, nullptr))
            m_length = read;
    }
    CloseHandle(file);
    return true;
}

/* false: the file ends early or the chunk has no valid name */
bool PngReader::NextChunk(Chunk &chunk)
{
    if (m_length - m_position < 12)
        return false;
    const uint8_t *start = m_data + m_position;
    chunk.length = BigEndian(start);
    if (chunk.length > m_length - m_position - 12)
        return false;
    for (int i = 4; i < 8; i++) {
        const uint8_t letter = static_cast<uint8_t>(start[i] | 0x20);
        if (letter < 'a' || letter > 'z')
            return false;
    }
    chunk.type = BigEndian(start + 4);
    chunk.data = start + 8;
    chunk.checksumMatches = ChunkChecksum(start + 4, chunk.length + 4) == BigEndian(start + 8 + chunk.length);
    m_position += chunk.length + 12;
    return true;
}

bool PngReader::HandleHeaderChunk(const Chunk &chunk)
{
    if (m_hasHeader || chunk.length != 13)
        return false;
    m_header.width = BigEndian(chunk.data);
    m_header.height = BigEndian(chunk.data + 4);
    m_header.bitDepth = chunk.data[8];
    m_header.colorType = chunk.data[9];
    m_header.interlace = chunk.data[12];
    const uint8_t depth = m_header.bitDepth;
    const uint8_t color = m_header.colorType;
    if (m_header.width == 0 || m_header.width > 0x7FFFFFFFu || m_header.height == 0 || m_header.height > 0x7FFFFFFFu)
        return false;
    if (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16)
        return false;
    if (color != PngHeader::kColorGray && color != PngHeader::kColorRgb && color != PngHeader::kColorPalette &&
        color != PngHeader::kColorGrayAlpha && color != PngHeader::kColorRgbAlpha)
        return false;
    if ((color == PngHeader::kColorPalette && depth > 8) ||
        ((color == PngHeader::kColorRgb || color == PngHeader::kColorGrayAlpha || color == PngHeader::kColorRgbAlpha) &&
         depth < 8))
        return false;
    if (chunk.data[10] != 0 || chunk.data[11] != 0 || m_header.interlace > 1)
        return false;
    m_header.channels = color == PngHeader::kColorRgb ? 3 : color == PngHeader::kColorGrayAlpha ? 2
                      : color == PngHeader::kColorRgbAlpha ? 4 : 1;
    m_header.pixelDepth = static_cast<uint8_t>(depth * m_header.channels);
    m_hasHeader = true;
    return true;
}

bool PngReader::HandlePaletteChunk(const Chunk &chunk)
{
    if (m_hasPalette)
        return false;
    if (chunk.length % 3 != 0)
        return m_header.colorType != PngHeader::kColorPalette;
    m_header.paletteCount = chunk.length / 3;
    const uint32_t stored = m_header.paletteCount < PngHeader::kPaletteCapacity ? m_header.paletteCount
                                                                              : PngHeader::kPaletteCapacity;
    __builtin_memcpy(m_header.palette, chunk.data, stored * 3);
    m_hasPalette = true;
    return true;
}

bool PngReader::ReadHeader()
{
    static const uint8_t kSignature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (m_length < sizeof(kSignature))
        return false;
    for (uint32_t i = 0; i < sizeof(kSignature); i++)
        if (m_data[i] != kSignature[i])
            return false;
    m_position = sizeof(kSignature);

    for (;;) {
        /* png_read_info stops after the name of the first IDAT: its data and checksum are read with the image */
        if (m_length - m_position >= 8 && BigEndian(m_data + m_position + 4) == kDataChunk)
            return m_hasHeader && (m_header.colorType != PngHeader::kColorPalette || m_hasPalette);
        Chunk chunk;
        if (!NextChunk(chunk))
            return false;
        const bool isAncillary = (chunk.type & kAncillaryBit) != 0;
        if (!isAncillary && !chunk.checksumMatches)
            return false;
        if (chunk.type == kHeaderChunk) {
            if (!HandleHeaderChunk(chunk))
                return false;
            continue;
        }
        if (!m_hasHeader)
            return false;
        if (chunk.type == kPaletteChunk) {
            if (!HandlePaletteChunk(chunk))
                return false;
        } else if (!isAncillary) {
            return false; /* IEND without an image, or an unknown critical chunk */
        }
    }
}

/* removes the row filters and, for an interlaced image, puts the pixels of the seven passes in place */
bool PngReader::Unfilter(uint8_t *filtered, uint8_t *pixels) const
{
    const uint32_t pixelBytes = m_header.channels;
    const uint32_t rowBytes = m_header.RowBytes();
    const int passes = m_header.interlace != 0 ? 7 : 1;
    for (int pass = 0; pass < passes; pass++) {
        const InterlacePass &grid = m_header.interlace != 0 ? kAdam7[pass] : kSinglePass;
        const uint32_t columns = PassExtent(m_header.width, grid.firstColumn, grid.columnStep);
        const uint32_t rows = PassExtent(m_header.height, grid.firstRow, grid.rowStep);
        if (columns == 0 || rows == 0)
            continue;
        const uint32_t passRowBytes = columns * pixelBytes;
        const uint8_t *previous = nullptr;
        for (uint32_t row = 0; row < rows; row++) {
            const uint8_t filter = *filtered++;
            uint8_t *line = filtered;
            if (filter > 4)
                line[0] = 0; /* libpng 1.0.6 warns and clears the first byte */
            for (uint32_t i = 0; i < passRowBytes; i++) {
                const int left = i >= pixelBytes ? line[i - pixelBytes] : 0;
                const int up = previous != nullptr ? previous[i] : 0;
                const int upLeft = previous != nullptr && i >= pixelBytes ? previous[i - pixelBytes] : 0;
                switch (filter) {
                case 1: line[i] = static_cast<uint8_t>(line[i] + left); break;
                case 2: line[i] = static_cast<uint8_t>(line[i] + up); break;
                case 3: line[i] = static_cast<uint8_t>(line[i] + (left + up) / 2); break;
                case 4: line[i] = static_cast<uint8_t>(line[i] + PaethPredictor(left, up, upLeft)); break;
                default: break;
                }
            }
            uint8_t *target = pixels + (grid.firstRow + row * grid.rowStep) * rowBytes + grid.firstColumn * pixelBytes;
            for (uint32_t column = 0; column < columns; column++)
                __builtin_memcpy(target + column * grid.columnStep * pixelBytes, line + column * pixelBytes, pixelBytes);
            previous = line;
            filtered += passRowBytes;
        }
    }
    return true;
}

bool PngReader::ReadImage(uint8_t *pixels)
{
    if (m_header.bitDepth != 8 || (m_header.channels != 1 && m_header.channels != 3))
        return false;

    /* the consecutive IDAT chunks are one zlib stream */
    uint8_t *compressed = Allocate(m_length);
    if (compressed == nullptr)
        return false;
    uint32_t compressedLength = 0;
    for (;;) {
        const uint32_t start = m_position;
        Chunk chunk;
        if (!NextChunk(chunk))
            break;
        if (chunk.type != kDataChunk) {
            m_position = start;
            break;
        }
        if (!chunk.checksumMatches) {
            Release(compressed);
            return false;
        }
        __builtin_memcpy(compressed + compressedLength, chunk.data, chunk.length);
        compressedLength += chunk.length;
    }

    uint32_t filteredLength = 0;
    const int passes = m_header.interlace != 0 ? 7 : 1;
    for (int pass = 0; pass < passes; pass++) {
        const InterlacePass &grid = m_header.interlace != 0 ? kAdam7[pass] : kSinglePass;
        const uint32_t columns = PassExtent(m_header.width, grid.firstColumn, grid.columnStep);
        const uint32_t rows = PassExtent(m_header.height, grid.firstRow, grid.rowStep);
        if (columns != 0 && rows != 0)
            filteredLength += rows * (columns * m_header.channels + 1);
    }

    uint8_t *filtered = Allocate(filteredLength);
    const bool decoded = filtered != nullptr &&
                         Inflater(compressed, compressedLength, filtered, filteredLength).Run() &&
                         Unfilter(filtered, pixels);
    Release(filtered);
    Release(compressed);
    if (!decoded)
        return false;

    if (m_header.colorType == PngHeader::kColorRgb) {
        const uint32_t pixelCount = m_header.width * m_header.height;
        for (uint32_t i = 0; i < pixelCount; i++) {
            const uint8_t red = pixels[i * 3];
            pixels[i * 3] = pixels[i * 3 + 2];
            pixels[i * 3 + 2] = red;
        }
    }
    return ReadEnd();
}

/* the chunks after the image, up to IEND */
bool PngReader::ReadEnd()
{
    for (;;) {
        Chunk chunk;
        if (!NextChunk(chunk))
            return false;
        const bool isAncillary = (chunk.type & kAncillaryBit) != 0;
        if (!isAncillary && !chunk.checksumMatches)
            return false;
        if (chunk.type == kEndChunk)
            return true;
        if (chunk.type == kHeaderChunk || (chunk.type == kDataChunk && chunk.length != 0))
            return false;
        if (!isAncillary && chunk.type != kPaletteChunk && chunk.type != kDataChunk)
            return false;
    }
}

}
