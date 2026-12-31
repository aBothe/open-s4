/* io/PackedEncoder.hpp - the packed format's encoder of the save files and the libraries (the compressor of
 * the chunk records, docs/packed-format.md): the state of the encoder (0x18 bytes, from 0x5891C0 / 0x59F300), its
 * code table (0x0C bytes, at +8), the window (64 KB ring, at +0), and the hash heads (at +0x14). The block
 * writer (0x59F410) keeps a bit writer on its stack (io::PackedBits, 0x1C bytes, the "ctx" of the original).
 *
 * Names are guesses from the layout (the original has no symbols); the addresses are in the comments.
 */
#ifndef S4R_PACKEDENCODER_HPP
#define S4R_PACKEDENCODER_HPP

#include "msvc6.h"

namespace io {

/* one entry of the code table: the code length (short) and the code (ushort), 4 bytes (table 0x667260 default) */
struct PackedCode {
    int16_t  len;   /* +0 */
    uint16_t code;  /* +2 */
};

/* the code table (0x0C bytes) at io::PackedEncoder+8, the object H of the original */
struct PackedCodeTable {
    uint16_t   *counts;     /* +0: 274 symbol counts (0x224 bytes, the first ones are halved at each header) */
    int         blockLeft;  /* +4: symbols left before the next header (0x1000 after a header) */
    io::PackedCode *table;      /* +8: 274 entries (0x448 bytes) */

    /* 0x5A01A0 (thiscall, no arguments; ret 0): frees the table (+8), then the counts (+0). The original's exception scope
     * frees the counts again when the table's free throws (operator delete does not). */
    void Destruct();
};

/* the encoder (0x18 bytes) */
struct PackedEncoder {
    uint8_t         *window; /* +0: the 64 KB window (its last 0x100 bytes are zero) */
    uint32_t         pos;    /* +4: position in the window (the low 16 bits index it) */
    io::PackedCodeTable  code;   /* +8 */
    uint16_t        *head;   /* +0x14: the hash heads (32768 positions, 0xFFFF = none) */

    static io::PackedEncoder *New();                                  /* 0x5891c0: operator new and the constructor */
    static void Delete(io::PackedEncoder *self);                      /* 0x589210: destructor and operator delete */
    void Construct();                                             /* 0x59f300 */
    void Destruct();                                              /* 0x59f390 */
    unsigned Block(uint8_t *out, const uint8_t *in, unsigned n);  /* 0x59f410: packs n bytes, returns the bytes written */
};

/* the bit writer of Block (the "ctx" of the original, 0x1C bytes on its stack) */
struct PackedBits {
    io::PackedCodeTable *code;   /* +0x00: the code table (&E->code) */
    uint16_t        *counts; /* +0x04 */
    int             *left;   /* +0x08: &E->code.blockLeft */
    uint8_t         *out;    /* +0x0C */
    uint8_t         *outBase;/* +0x10 */
    uint32_t         acc;    /* +0x14: the bit accumulator, most significant bit first */
    int              bits;   /* +0x18: bits in the accumulator */
};

/* the counts of the 274 symbols as pairs (index, count), sorted by count; the counts are halved (io/PackedSort.cpp,
 * 0x5A00D0). Used by the encoder's code assignment and by the decoder's table rebuild. */
int PackedCountsSort(uint16_t *counts, uint16_t *pairs);

/* hook entry points (original addresses in the comments); defined inside io in PackedEncoder.cpp */
io::PackedEncoder *CC_CDECL S4R_PackedEncoder_New();                                         /* 0x5891c0 */
void CC_CDECL S4R_PackedEncoder_Delete(io::PackedEncoder *self);                             /* 0x589210 */
void CC_FASTCALL S4R_PackedEncoder_Construct(io::PackedEncoder *self);                       /* 0x59f300 */
void CC_THISCALL S4R_PackedCodeTable_Destruct(io::PackedCodeTable *self); /* 0x5A01A0; ret 0 */
void CC_FASTCALL S4R_PackedEncoder_Destruct(io::PackedEncoder *self);                        /* 0x59f390 */
unsigned CC_CDECL S4R_PackedBlock(io::PackedEncoder *self, uint8_t *out, const uint8_t *in, unsigned n); /* 0x5891f0 */
unsigned CC_THISCALL S4R_PackedEncoder_Block(io::PackedEncoder *self, uint8_t *out, const uint8_t *in, unsigned n); /* 0x59f410 */

}

static_assert(sizeof(io::PackedCode) == 4, "io::PackedCode");
static_assert(sizeof(io::PackedCodeTable) == 0x0C, "io::PackedCodeTable");
static_assert(sizeof(io::PackedEncoder) == 0x18, "io::PackedEncoder");
static_assert(sizeof(io::PackedBits) == 0x1C, "io::PackedBits");

#endif
