/*
 * MapAccessPackedDecoder.hpp - engine::mapaccess::MapAccessPackedDecoder, the packed format's decoder object (0x98 bytes) as
 * MapAccess.dll (image base 0x19C00000) has it. The same layout as io::PackedDecoder; the tables are the DLL's own. The name
 * is a guess from the layout. It is a different object from MapAccessCompressor (0x18 bytes, the compressor).
 *   +0x00 window:    the 64 KB window (its last 0x100 bytes are zero)
 *   +0x04 position:  the position in the window
 *   +0x08 table:     the code table (Table, 0x88 bytes): the counts, the 16 groups and the sorted symbols
 *   +0x90 bits:      the bit buffer, the next bit is the most significant
 *   +0x94 bitCount:  the bits in the buffer
 * Rebuilt: 0x19C052D0 (Construct), 0x19C05340 (Destruct), 0x19C053A0 (Decode), and the table's 0x19C05200 (Table::Construct)
 * and 0x19C05270 (Table::Destruct). The constructor's and destructor's SEH frames are not reproduced (no exception passes).
 * Rebuilt too: 0x19C030F0 (DecodeCInterface, the cdecl wrapper that calls Decode). Not rebuilt: 0x19C030D0 (the object's creation).
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDDECODER_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDDECODER_HPP

#include "msvc6.h"
#include "engine/mapaccess/MapAccessPackedSymbol.hpp"

namespace engine {
namespace mapaccess {

class MapAccessPackedDecoder {
public:
    /* the window (64 KB) and the object's size */
    static constexpr uint32_t kWindowBytes = 0x10000;
    static constexpr uint32_t kObjectBytes = 0x98;
    /* the counts and the sorted symbols: 274 words each (0x224 bytes) */
    static constexpr uint32_t kTableWordBytes = 0x224;
    /* the groups of the code table: 16 groups of (bit count, first index) */
    static constexpr uint32_t kGroupCount = 16;

    /* one extra-bits entry (8 bytes): the number of extra bits (+0) and their base (+4). The length table (0x19C093C8) is
     * by symbol, the distance table (0x19C09C48) by slot */
    struct Extra {
        int32_t bits; /* +0 */
        int32_t base; /* +4 */
    };

    /* the code table (0x88 bytes at the decoder's +8): the counts (+0), the 16 groups as dword pairs (+4: bit count, first
     * index), the sorted symbols (+0x84). Its methods are the listing's 0x19C05200 and 0x19C05270. */
    class Table {
    public:
        uint16_t *counts;          /* +0x00: the counts of the 274 symbols (0x224 bytes) */
        uint32_t groups[32];       /* +0x04: 16 groups of (bit count, first index) */
        uint16_t *sorted;          /* +0x84: the 274 symbols in their sorted order (0x224 bytes) */

        /* 0x19C05200 (thiscall, no arguments; ret 0; returns this): the counts (AllocateCounts, zeroed), the sorted symbols
         * (a copy of the first table at 0x19C099E0) and the groups (a copy of 0x19C09960) */
        Table *Construct();

        /* 0x19C05270 (thiscall, no arguments; ret 0): operator delete of the sorted symbols, then FreeCounts */
        void Destruct();
    };

    uint8_t *window;      /* +0x00 */
    uint32_t position;    /* +0x04 */
    Table table;          /* +0x08 */
    uint32_t bits;        /* +0x90 */
    int32_t bitCount;     /* +0x94 */

    /* 0x19C052D0 (thiscall, no arguments; ret 0; returns this): the window (its last 0x100 bytes zeroed), position 0, the
     * table (Table::Construct), the bit buffer empty */
    MapAccessPackedDecoder *Construct();

    /* 0x19C05340 (thiscall, no arguments; ret 0): table.Destruct(), then operator delete of the window */
    void Destruct();

    /* 0x19C053A0 (thiscall, four arguments: dst, destinationLeft, in, inLeft; ret 0x10; returns bool in eax). Decodes in
     * (*inLeft bytes) into dst (*destinationLeft bytes of room). True when the end symbol was reached: the two counts are
     * then the room and the bytes left (decreased by what was written and read). False when the data are bad or too long;
     * the counts are then not changed */
    bool Decode(uint8_t *dst, int32_t *destinationLeft, const uint8_t *in, int32_t *inLeft);

private:
    /* appends the next input byte at the bit count (the caller checks that a byte is left) */
    void AppendByte(const uint8_t *&cur);
};

static_assert(sizeof(MapAccessPackedDecoder) == 0x98, "MapAccessPackedDecoder is 0x98 bytes");
static_assert(sizeof(MapAccessPackedDecoder::Table) == 0x88, "MapAccessPackedDecoder::Table is 0x88 bytes");
static_assert(sizeof(MapAccessPackedDecoder::Extra) == 8, "MapAccessPackedDecoder::Extra is 8 bytes");
static_assert(offsetof(MapAccessPackedDecoder, window) == 0x00, "MapAccessPackedDecoder::window");
static_assert(offsetof(MapAccessPackedDecoder, position) == 0x04, "MapAccessPackedDecoder::position");
static_assert(offsetof(MapAccessPackedDecoder, table) == 0x08, "MapAccessPackedDecoder::table");
static_assert(offsetof(MapAccessPackedDecoder, bits) == 0x90, "MapAccessPackedDecoder::bits");
static_assert(offsetof(MapAccessPackedDecoder, bitCount) == 0x94, "MapAccessPackedDecoder::bitCount");
static_assert(offsetof(MapAccessPackedDecoder::Table, counts) == 0x00, "MapAccessPackedDecoder::Table::counts");
static_assert(offsetof(MapAccessPackedDecoder::Table, groups) == 0x04, "MapAccessPackedDecoder::Table::groups");
static_assert(offsetof(MapAccessPackedDecoder::Table, sorted) == 0x84, "MapAccessPackedDecoder::Table::sorted");

/* hook entry points (original addresses in the comments) */
MapAccessPackedDecoder::Table *CC_THISCALL S4R_MapAccessPackedDecoderTable_Construct(MapAccessPackedDecoder::Table *self); /* 0x19C05200 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessPackedDecoderTable_Destruct(MapAccessPackedDecoder::Table *self);                             /* 0x19C05270 (thiscall, ret 0) */
MapAccessPackedDecoder *CC_THISCALL S4R_MapAccessPackedDecoder_Construct(MapAccessPackedDecoder *self);                    /* 0x19C052D0 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessPackedDecoder_Destruct(MapAccessPackedDecoder *self);                                        /* 0x19C05340 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_MapAccessPackedDecoder_Decode(MapAccessPackedDecoder *self, uint8_t *dst, int32_t *destinationLeft,
                                                   const uint8_t *in, int32_t *inLeft);                                    /* 0x19C053A0 (thiscall, ret 0x10) */
uint32_t CC_CDECL S4R_MapAccessPackedDecoder_DecodeCInterface(MapAccessPackedDecoder *self, uint8_t *dst, int32_t *destinationLeft,
                                                              const uint8_t *in, int32_t *inLeft); /* 0x19C030F0 (cdecl, ret 0) */

} /* namespace mapaccess */
} /* namespace engine */

#endif
