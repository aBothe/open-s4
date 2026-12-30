/* util/JpegWriter.cpp - see JpegWriter.hpp. The tables are those of the JPEG standard, annex K. */
#include "util/JpegWriter.hpp"

namespace util {

namespace {

/* the order in which the 64 coefficients are written: position in the file -> position in the block */
const uint8_t kZigZag[64] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

const uint8_t kLuminanceTable[64] = {
    16, 11, 10, 16,  24,  40,  51,  61, 12, 12, 14, 19,  26,  58,  60,  55, 14, 13, 16, 24,  40,  57,  69,  56, 14, 17, 22, 29,  51,  87,  80,  62,
    18, 22, 37, 56,  68, 109, 103,  77, 24, 35, 55, 64,  81, 104, 113,  92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103,  99};

const uint8_t kChrominanceTable[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};

const uint8_t kDcLuminanceCounts[16]   = {0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
const uint8_t kDcChrominanceCounts[16] = {0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0};
const uint8_t kDcValues[12]            = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

const uint8_t kAcLuminanceCounts[16] = {0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D};
const uint8_t kAcLuminanceValues[162] = {
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08,
    0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28,
    0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
    0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
    0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6,
    0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
    0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};

const uint8_t kAcChrominanceCounts[16] = {0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77};
const uint8_t kAcChrominanceValues[162] = {
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91,
    0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0, 0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26,
    0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
    0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
    0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4,
    0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
    0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};

/* cos(k * pi / 16) */
const float kCosine[9] = {1.0f, 0.98078528f, 0.92387953f, 0.83146961f, 0.70710678f, 0.55557023f, 0.38268343f, 0.19509032f, 0.0f};

/* cos(k * pi / 16) for any k >= 0 */
float Cosine(int k)
{
    k &= 31;
    if (k > 16)
        k = 32 - k;
    return k > 8 ? -kCosine[16 - k] : kCosine[k];
}

/* the forward transform of one row or column, without the factor 1/2 */
void Transform(const float *in, float *out, int step)
{
    for (int u = 0; u < 8; ++u) {
        float sum = 0.0f;
        for (int x = 0; x < 8; ++x)
            sum += in[x * step] * Cosine((2 * x + 1) * u);
        out[u * step] = u == 0 ? sum * kCosine[4] : sum;
    }
}

/* the standard table scaled to the quality, as libjpeg scales it */
void ScaleTable(const uint8_t *base, int quality, uint8_t *table)
{
    const int scale = quality < 50 ? 5000 / quality : 200 - quality * 2;
    for (int i = 0; i < 64; ++i) {
        const int value = (base[i] * scale + 50) / 100;
        table[i] = static_cast<uint8_t>(value < 1 ? 1 : value > 255 ? 255 : value);
    }
}

} /* namespace */

void JpegWriter::Flush()
{
    DWORD written = 0;
    if (m_used != 0 && (!WriteFile(m_file, m_buffer, m_used, &written, nullptr) || written != m_used))
        m_failed = true;
    m_used = 0;
}

void JpegWriter::Byte(uint8_t value)
{
    if (m_used == kBufferSize)
        Flush();
    m_buffer[m_used++] = value;
}

void JpegWriter::Word(uint16_t value)
{
    Byte(static_cast<uint8_t>(value >> 8));
    Byte(static_cast<uint8_t>(value));
}

void JpegWriter::Bytes(const uint8_t *data, int count)
{
    for (int i = 0; i < count; ++i)
        Byte(data[i]);
}

/* the entropy coded bits; a byte 0xFF is followed by a zero, so that it is no marker */
void JpegWriter::Bits(uint32_t value, int count)
{
    m_bits = (m_bits << count) | (value & ((1u << count) - 1));
    m_bitCount += count;
    while (m_bitCount >= 8) {
        const uint8_t byte = static_cast<uint8_t>(m_bits >> (m_bitCount - 8));
        Byte(byte);
        if (byte == 0xFF)
            Byte(0);
        m_bitCount -= 8;
    }
}

void JpegWriter::HuffmanTable(uint8_t id, const uint8_t *counts, const uint8_t *values, HuffmanCodes &codes)
{
    int total = 0;
    uint16_t code = 0;
    for (int length = 1; length <= 16; ++length) {
        for (int i = 0; i < counts[length - 1]; ++i, ++total, ++code) {
            codes.code[values[total]] = code;
            codes.length[values[total]] = static_cast<uint8_t>(length);
        }
        code <<= 1;
    }
    Word(0xFFC4);
    Word(static_cast<uint16_t>(2 + 1 + 16 + total));
    Byte(id);
    Bytes(counts, 16);
    Bytes(values, total);
}

void JpegWriter::Headers(int width, int height, const uint8_t *luminance, const uint8_t *chrominance)
{
    static const uint8_t kJfif[14] = {'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0};
    Word(0xFFD8);
    Word(0xFFE0);
    Word(2 + sizeof kJfif);
    Bytes(kJfif, sizeof kJfif);
    for (uint8_t id = 0; id < 2; ++id) {
        const uint8_t *table = id == 0 ? luminance : chrominance;
        Word(0xFFDB);
        Word(2 + 1 + 64);
        Byte(id);
        for (int i = 0; i < 64; ++i)
            Byte(table[kZigZag[i]]);
    }
    Word(0xFFC0); /* baseline frame: 8 bit, three components of one block each */
    Word(2 + 6 + 3 * 3);
    Byte(8);
    Word(static_cast<uint16_t>(height));
    Word(static_cast<uint16_t>(width));
    Byte(3);
    for (uint8_t component = 1; component <= 3; ++component) {
        Byte(component);
        Byte(0x11);
        Byte(component == 1 ? 0 : 1);
    }
    HuffmanTable(0x00, kDcLuminanceCounts, kDcValues, m_luminanceDc);
    HuffmanTable(0x10, kAcLuminanceCounts, kAcLuminanceValues, m_luminanceAc);
    HuffmanTable(0x01, kDcChrominanceCounts, kDcValues, m_chrominanceDc);
    HuffmanTable(0x11, kAcChrominanceCounts, kAcChrominanceValues, m_chrominanceAc);
    Word(0xFFDA);
    Word(2 + 1 + 3 * 2 + 3);
    Byte(3);
    for (uint8_t component = 1; component <= 3; ++component) {
        Byte(component);
        Byte(component == 1 ? 0x00 : 0x11);
    }
    Byte(0);
    Byte(63);
    Byte(0);
}

/* the code of (run of zeros, size of value), then the value's bits */
void JpegWriter::Value(const HuffmanCodes &codes, int run, int value)
{
    int size = 0;
    for (int magnitude = value < 0 ? -value : value; magnitude != 0; magnitude >>= 1)
        ++size;
    const int symbol = (run << 4) | size;
    Bits(codes.code[symbol], codes.length[symbol]);
    if (size != 0)
        Bits(static_cast<uint32_t>(value < 0 ? value - 1 : value), size);
}

int JpegWriter::Block(const float *samples, const uint8_t *table, int previousDc, const HuffmanCodes &dc, const HuffmanCodes &ac)
{
    float rows[64];
    float coefficients[64];
    for (int y = 0; y < 8; ++y)
        Transform(samples + y * 8, rows + y * 8, 1);
    for (int x = 0; x < 8; ++x)
        Transform(rows + x, coefficients + x, 8);

    int quantized[64];
    for (int i = 0; i < 64; ++i) {
        const int position = kZigZag[i];
        const float scaled = coefficients[position] * 0.25f / static_cast<float>(table[position]);
        quantized[i] = static_cast<int>(scaled < 0.0f ? scaled - 0.5f : scaled + 0.5f);
    }

    Value(dc, 0, quantized[0] - previousDc);
    int run = 0;
    for (int i = 1; i < 64; ++i) {
        if (quantized[i] == 0) {
            ++run;
            continue;
        }
        for (; run > 15; run -= 16)
            Bits(ac.code[0xF0], ac.length[0xF0]); /* sixteen zeros */
        Value(ac, run, quantized[i]);
        run = 0;
    }
    if (run != 0)
        Bits(ac.code[0], ac.length[0]); /* end of block */
    return quantized[0];
}

bool JpegWriter::SaveBgr(const char *path, const uint8_t *pixels, int width, int height, int quality)
{
    if (pixels == nullptr || width <= 0 || height <= 0 || width > 0xFFFF || height > 0xFFFF)
        return false;
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    quality = quality < 1 ? 1 : quality > 100 ? 100 : quality;
    uint8_t luminanceTable[64], chrominanceTable[64];
    ScaleTable(kLuminanceTable, quality, luminanceTable);
    ScaleTable(kChrominanceTable, quality, chrominanceTable);

    JpegWriter writer(file);
    writer.Headers(width, height, luminanceTable, chrominanceTable);

    int dcY = 0, dcBlue = 0, dcRed = 0;
    for (int top = 0; top < height; top += 8) {
        for (int left = 0; left < width; left += 8) {
            float y[64], blue[64], red[64];
            for (int i = 0; i < 64; ++i) {
                /* past the right or bottom edge the last pixel is repeated */
                const int column = left + (i & 7) < width ? left + (i & 7) : width - 1;
                const int row = top + (i >> 3) < height ? top + (i >> 3) : height - 1;
                const uint8_t *pixel = pixels + (row * width + column) * 3;
                const float b = pixel[0], g = pixel[1], r = pixel[2];
                y[i] = 0.299f * r + 0.587f * g + 0.114f * b - 128.0f;
                blue[i] = -0.168736f * r - 0.331264f * g + 0.5f * b;
                red[i] = 0.5f * r - 0.418688f * g - 0.081312f * b;
            }
            dcY = writer.Block(y, luminanceTable, dcY, writer.m_luminanceDc, writer.m_luminanceAc);
            dcBlue = writer.Block(blue, chrominanceTable, dcBlue, writer.m_chrominanceDc, writer.m_chrominanceAc);
            dcRed = writer.Block(red, chrominanceTable, dcRed, writer.m_chrominanceDc, writer.m_chrominanceAc);
        }
    }
    writer.Bits(0x7F, 7); /* the last byte is filled with ones */
    writer.Word(0xFFD9);
    writer.Flush();
    CloseHandle(file);
    return !writer.m_failed;
}

} /* namespace util */
