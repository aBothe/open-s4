/* resources/logos/PngReader.hpp - reads a PNG file the way RTComp.dll asks libpng 1.0.6 to (statically linked there)
 *
 * The one transformation the DLL sets is png_set_bgr (0x100060D0): RGB rows are delivered as blue, green, red. A palette
 * image delivers its indices and keeps its palette as red, green, blue. tRNS, gAMA and the other ancillary chunks are
 * ignored. Only 8 bit images of one or three channels can be read (all the DLL accepts); any header can be read.
 *
 * In the original every libpng error or warning crashes the program: its handlers (0x100073B0 for warnings) take the
 * address of the import slot of _iob for the array and print to 0x1001909C, which is read-only. Here a damaged file is
 * reported as unreadable and a damaged ancillary chunk is ignored. */
#ifndef S4R_PNG_READER_HPP
#define S4R_PNG_READER_HPP

#include "resources/logos/PngHeader.hpp"

namespace resources::logos {

class PngReader final {
public:
    PngReader() = default;
    ~PngReader();
    PngReader(const PngReader &) = delete;
    PngReader &operator=(const PngReader &) = delete;

    bool Open(const char *fileName); /* false: the file cannot be opened */
    bool ReadHeader();               /* png_read_info: everything before the first IDAT */
    bool ReadImage(uint8_t *pixels); /* png_read_image and png_read_end; pixels holds RowBytes() * height */

    const PngHeader &Header() const { return m_header; }

private:
    struct Chunk {
        uint32_t       type;
        const uint8_t *data;
        uint32_t       length;
        bool           checksumMatches;
    };

    bool NextChunk(Chunk &chunk);
    bool HandleHeaderChunk(const Chunk &chunk);
    bool HandlePaletteChunk(const Chunk &chunk);
    bool Unfilter(uint8_t *filtered, uint8_t *pixels) const;
    bool ReadEnd();

    uint8_t  *m_data = nullptr;
    uint32_t  m_length = 0;
    uint32_t  m_position = 0;
    bool      m_hasHeader = false;
    bool      m_hasPalette = false;
    PngHeader m_header = {};
};

}

#endif
