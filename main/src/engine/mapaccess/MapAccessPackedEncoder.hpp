/*
 * MapAccessPackedEncoder.hpp - engine::mapaccess::MapAccessPackedEncoder, the bit writer of the packed format as
 * MapAccess.dll (image base 0x19C00000) has it: the object of 0x1C bytes that the block writer keeps (the listing's
 * "this" of 0x19C04DB0, 0x19C050C0 and 0x19C05130). The same layout as io::PackedBits. The name is a guess.
 *   +0x00 codeTable:   MapAccessPackedCodeTable (its table gives the code of each symbol)
 *   +0x04 counts:      the counts of the symbols (the table's counts; each emitted symbol is counted)
 *   +0x08 blockLeft:   pointer to the table's blockLeft (symbols left before the next header)
 *   +0x0C out:         the output cursor
 *   +0x10 outBase:     the start of the output (Finish returns out - outBase)
 *   +0x14 accumulator: the bits not yet written, most significant bit first
 *   +0x18 bits:        the number of bits in accumulator
 * Rebuilt: 0x19C04BB0 (WriteBlockHeader), 0x19C04CE0 (EmitLiterals), 0x19C04DB0 (EmitRun), 0x19C050C0 (AddBits),
 * 0x19C05130 (Finish). WriteBlockHeader calls MapAccessModel::BuildCodeTable (0x19C048B0) on the code table.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDENCODER_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDENCODER_HPP

#include "msvc6.h"
#include "engine/mapaccess/MapAccessPackedCodeTable.hpp"

namespace engine {
namespace mapaccess {

class MapAccessPackedEncoder {
public:
    /* a match length (the length minus 4) below this has a short symbol (0x100 + length) */
    static constexpr uint32_t kShortMatchLimit = 8;
    /* a match length below this uses one entry of the match table, from this one on the long entries */
    static constexpr uint32_t kMediumMatchLimit = 0x26;

    /* one entry of the table of the match lengths (12 bytes at 0x19C094A8): the symbol (+0), the extra bits (+4) and the
     * base of the extra bits (+8) */
    struct MatchEntry {
        uint16_t symbol; /* +0 */
        int32_t bits;    /* +4 */
        uint16_t base;   /* +8 */
    };

    /* one entry of the table of the distances (8 bytes at 0x19C09560): the number of extra bits (+0) and the code (+4) */
    struct DistanceEntry {
        int32_t bits;    /* +0 */
        uint16_t code;   /* +4 */
        uint16_t padding; /* +6 */
    };

    MapAccessPackedCodeTable *codeTable; /* +0x00 */
    uint16_t *counts;                    /* +0x04 */
    int32_t *blockLeft;                  /* +0x08 */
    uint8_t *out;                        /* +0x0C */
    uint8_t *outBase;                    /* +0x10 */
    uint32_t accumulator;                /* +0x14 */
    int32_t bits;                        /* +0x18 */

    /* 0x19C04DB0 (thiscall, four arguments: literals, literalCount, matchLengthMinusFour, distanceValue; ret 0x10). Writes
     * the literals (through 0x19C04CE0), then one match: a length symbol with its extra bits and the distance */
    void EmitRun(const uint8_t *literals, uint32_t literalCount, uint32_t matchLengthMinusFour, uint32_t distanceValue);

    /* 0x19C050C0 (thiscall, two arguments: length, value; ret 8). Appends the low `length` bits of value to the
     * accumulator and writes two bytes when 16 or more bits are waiting */
    void AddBits(int32_t length, uint32_t value);

    /* 0x19C05130 (thiscall, no arguments; ret 0; returns out - outBase). Writes the end symbol, then the rest of the
     * accumulator, a byte at a time */
    int32_t Finish();

    /* 0x19C04BB0 (thiscall, no arguments; ret 0): the block header. Sets blockLeft to 2 and counts it, writes the code of
     * the new-table symbol (0x110), then the 16 code lengths as unary deltas (the lengths come from 0x19C048B0) */
    void WriteBlockHeader();

    /* 0x19C04CE0 (thiscall, two arguments: src, count; ret 8): the literal bytes, each one a symbol (EmitSymbol) */
    void EmitLiterals(const uint8_t *src, uint32_t count);

private:
    /* counts and writes one symbol with its code (the inline part of the listing's symbol writes) */
    void EmitSymbol(uint32_t symbol);

    /* writes the distance: the slot is the distance's top bits, its code and the low 9 bits */
    void EmitDistance(uint32_t distanceValue);

    /* writes two bytes of the accumulator (the listing's flush at 0x19C04F71) */
    void FlushTwoBytes();
};

static_assert(sizeof(MapAccessPackedEncoder) == 0x1C, "MapAccessPackedEncoder is 0x1C bytes");
static_assert(offsetof(MapAccessPackedEncoder, codeTable) == 0x00, "MapAccessPackedEncoder::codeTable");
static_assert(offsetof(MapAccessPackedEncoder, counts) == 0x04, "MapAccessPackedEncoder::counts");
static_assert(offsetof(MapAccessPackedEncoder, blockLeft) == 0x08, "MapAccessPackedEncoder::blockLeft");
static_assert(offsetof(MapAccessPackedEncoder, out) == 0x0C, "MapAccessPackedEncoder::out");
static_assert(offsetof(MapAccessPackedEncoder, outBase) == 0x10, "MapAccessPackedEncoder::outBase");
static_assert(offsetof(MapAccessPackedEncoder, accumulator) == 0x14, "MapAccessPackedEncoder::accumulator");
static_assert(offsetof(MapAccessPackedEncoder, bits) == 0x18, "MapAccessPackedEncoder::bits");
static_assert(sizeof(MapAccessPackedEncoder::MatchEntry) == 12, "MapAccessPackedEncoder::MatchEntry is 12 bytes");
static_assert(sizeof(MapAccessPackedEncoder::DistanceEntry) == 8, "MapAccessPackedEncoder::DistanceEntry is 8 bytes");

/* hook entry points (original addresses in the comments) */
void CC_THISCALL S4R_MapAccessPackedEncoder_EmitRun(MapAccessPackedEncoder *self, const uint8_t *literals, uint32_t literalCount,
                                                    uint32_t matchLengthMinusFour, uint32_t distanceValue); /* 0x19C04DB0 (thiscall, ret 0x10) */
MapAccessPackedEncoder *CC_THISCALL S4R_MapAccessPackedEncoder_AddBits(MapAccessPackedEncoder *self, int32_t length, uint32_t value); /* 0x19C050C0 (thiscall, ret 8) */
int32_t CC_THISCALL S4R_MapAccessPackedEncoder_Finish(MapAccessPackedEncoder *self); /* 0x19C05130 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessPackedEncoder_WriteBlockHeader(MapAccessPackedEncoder *self); /* 0x19C04BB0 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessPackedEncoder_EmitLiterals(MapAccessPackedEncoder *self, const uint8_t *src, uint32_t count); /* 0x19C04CE0 (thiscall, ret 8) */

} /* namespace mapaccess */
} /* namespace engine */

#endif
