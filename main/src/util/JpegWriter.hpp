/* util/JpegWriter.hpp - writes a baseline JPEG file, for the screenshot (game/Screenshot.cpp). It stands in for SaveJpeg of
 * Utility.DLL, which used libjpeg: same quality scale and standard tables, but no chroma subsampling, so the files are
 * not byte for byte those of the original. */
#ifndef S4R_JPEGWRITER_HPP
#define S4R_JPEGWRITER_HPP

#include "msvc6.h"

namespace util {

class JpegWriter final {
public:
    /* Writes pixels (24 bit, blue first as GDI gives them, the top row first, width * 3 bytes per row) to a new file.
     * quality is 1 to 100. False when the file cannot be written. */
    static bool SaveBgr(const char *path, const uint8_t *pixels, int width, int height, int quality);

private:
    static constexpr uint32_t kBufferSize = 4096;

    struct HuffmanCodes {
        uint16_t code[256];
        uint8_t  length[256];
    };

    explicit JpegWriter(HANDLE file) : m_file(file) {}

    void Byte(uint8_t value);
    void Word(uint16_t value);
    void Bytes(const uint8_t *data, int count);
    void Bits(uint32_t value, int count);
    void Flush();

    void Headers(int width, int height, const uint8_t *luminance, const uint8_t *chrominance);
    void HuffmanTable(uint8_t id, const uint8_t *counts, const uint8_t *values, HuffmanCodes &codes);
    /* transforms, quantizes and writes one 8 x 8 block; returns its DC value, the prediction of the next one */
    int Block(const float *samples, const uint8_t *table, int previousDc, const HuffmanCodes &dc, const HuffmanCodes &ac);
    void Value(const HuffmanCodes &codes, int run, int value);

    HANDLE   m_file;
    uint8_t  m_buffer[kBufferSize];
    uint32_t m_used = 0;
    uint32_t m_bits = 0;
    int      m_bitCount = 0;
    bool     m_failed = false;
    HuffmanCodes m_luminanceDc{}, m_luminanceAc{}, m_chrominanceDc{}, m_chrominanceAc{};
};

} /* namespace util */

#endif
