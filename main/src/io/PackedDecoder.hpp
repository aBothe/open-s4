/* io/PackedDecoder.hpp - the packed format's decoder (the records of game.lib and gfx.lib, the chunk records of the save
 * files; the encoder is io/PackedEncoder.hpp): the object (0x98 bytes, from 0x589230 / 0x5A0C10): the window (64 KB, at
 * +0), its position (+4), the counts of the symbols (+8, shared with the encoder's shape), the 16 groups of (bit count,
 * first index) (+0xC), the symbols in their sorted order (+0x8C), and the bit buffer with its count (+0x90, +0x94).
 *
 * The driver 0x59DD00 (the archive key first, if the record is encrypted; then the object and the decode) is
 * S4R_PackedDecodeDriver. The per-file read 0x59DB70 of the archive (io/archive) is still original and calls it.
 *
 * Names are guesses from the layout; the addresses are in the comments.
 */
#ifndef S4R_PACKEDDECODER_HPP
#define S4R_PACKEDDECODER_HPP

#include "msvc6.h"

namespace io {

struct PackedDecoder {
    uint8_t  *window;     /* +0x00: the 64 KB window (its last 0x100 bytes are zero) */
    uint32_t  pos;        /* +0x04: the position in the window */
    uint16_t *counts;     /* +0x08: the counts of the 274 symbols (0x224 bytes, zeroed) */
    uint32_t  groups[32]; /* +0x0C: 16 groups of (bit count, first index): the next 4 bits give the group */
    uint16_t *sorted;     /* +0x8C: the 274 symbols in their sorted order (0x224 bytes) */
    uint32_t  bits;       /* +0x90: the bit buffer, the next bit is the most significant */
    int       nbits;      /* +0x94: bits in the buffer */

    static io::PackedDecoder *New();                                /* 0x589230: operator new and the constructor */
    static void Delete(io::PackedDecoder *self);                    /* 0x589270: destructor and operator delete */
    void Construct();                                           /* 0x5a0c10 (with 0x5a0b40 for the tables) */
    void Destruct();                                            /* 0x5a0c80 (with 0x5a0bb0) */

    /* the core (0x5a0ce0): decodes in[0..inLen) into dst[0..size); false when the data is bad or too long. On success
     * the two counts (when given) become the room left in dst and the bytes left in in (the original's out-parameters:
     * the caller passes the sizes and gets back the remainders). */
    bool Decode(uint8_t *dst, unsigned size, const uint8_t *in, unsigned inLen, int *outLen = nullptr, int *inLeft = nullptr);
};

}

static_assert(sizeof(io::PackedDecoder) == 0x98, "io::PackedDecoder");

/* hook entry points (original addresses in the comments) */
unsigned CC_STDCALL S4R_PackedDecodeDriver(uint8_t *dst, unsigned size, const uint8_t *src, unsigned srcLen, unsigned archive); /* 0x59dd00 */
int CC_CDECL S4R_PackedDecoder_Core(io::PackedDecoder *self, uint8_t *dst, int *outLen, const uint8_t *in, int *inLen); /* 0x589250 (the wrapper of 0x5a0ce0) */

/* the test of the decoder against the original (main/test/io/PackedDecoderTest.cpp, S4REBUILD_DECTEST=1) */
void S4R_PackedDecoderSelfTest();
io::PackedDecoder *CC_CDECL S4R_PackedDecoder_New();                                  /* 0x589230 */
void CC_CDECL S4R_PackedDecoder_Delete(io::PackedDecoder *self);                      /* 0x589270 */

#endif
