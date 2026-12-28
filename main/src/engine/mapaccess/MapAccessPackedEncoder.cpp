/*
 * MapAccessPackedEncoder.cpp - the bit writer of the packed format as MapAccess.dll has it (engine::mapaccess::
 * MapAccessPackedEncoder, header MapAccessPackedEncoder.hpp). Listings: 0x19C04BB0 (WriteBlockHeader), 0x19C04CE0
 * (EmitLiterals), 0x19C04DB0 (EmitRun), 0x19C050C0 (AddBits), 0x19C05130 (Finish). The writer keeps its bits in an
 * accumulator, most significant bit first, and writes two bytes whenever 16 or more bits wait. Every symbol written is
 * counted in the counts and the block header is written when blockLeft runs out.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessPackedSymbol.hpp"
#include "engine/mapaccess/MapAccessPackedCode.hpp"
#include "engine/mapaccess/MapAccessPackedCodeTable.hpp"
#include "engine/mapaccess/MapAccessPackedEncoder.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* 0x19C048B0 (thiscall, one argument: the 16 code lengths written out; ret 4; ecx = the code table): the code lengths.
   Open (not rebuilt yet), called by address from WriteBlockHeader */
typedef void(CC_THISCALL *CodeLengthsFunction)(MapAccessPackedCodeTable *codeTable, int32_t *lengths);
const uintptr_t kCodeLengthsAddress = 0x19C048B0;
/* the table of the match lengths (12-byte entries): by (length - 8) / 2 for the medium lengths, by (length - 0x26) / 32 for the long */
const uintptr_t kMatchEntriesAddress = 0x19C094A8;
/* the table of the distances (8-byte entries), by the distance's top bits */
const uintptr_t kDistanceEntriesAddress = 0x19C09560;
/* the end symbol's count index and code table index are the same (273) */
const uint32_t kEndSymbolIndex = kPackedEnd;

const MapAccessPackedEncoder::MatchEntry *MatchEntries()
{
    return reinterpret_cast<const MapAccessPackedEncoder::MatchEntry *>(kMatchEntriesAddress);
}

const MapAccessPackedEncoder::DistanceEntry *DistanceEntries()
{
    return reinterpret_cast<const MapAccessPackedEncoder::DistanceEntry *>(kDistanceEntriesAddress);
}

} /* namespace */

/* 0x19C04DB0 (thiscall, ret 0x10). The listing: the literals (0x19C04CE0). Then a length below 8 is the symbol 0x100 + length.
 * A length below 0x26 is the symbol of its table entry (entry (length - 8) / 2, with the low bit of the length as the first
 * extra bit) written as one code with its extra bits. A longer length is the entry's symbol + 4 and the entry's extra bits
 * (base << 4 with the low 5 bits of length - 0x26). Then the distance. */
void MapAccessPackedEncoder::EmitRun(const uint8_t *literals, uint32_t literalCount, uint32_t matchLengthMinusFour, uint32_t distanceValue)
{
    EmitLiterals(literals, literalCount);

    if (matchLengthMinusFour < kShortMatchLimit) {
        EmitSymbol(kPackedMatchLengthBase + matchLengthMinusFour);
    } else if (matchLengthMinusFour < kMediumMatchLimit) {
        uint32_t lowBit = (matchLengthMinusFour - kShortMatchLimit) & 1;
        const MatchEntry &entry = MatchEntries()[(matchLengthMinusFour - kShortMatchLimit) >> 1];
        uint32_t symbol = entry.symbol;
        --*blockLeft;
        if (*blockLeft <= 0)
            WriteBlockHeader();
        counts[symbol & 0xffff] += 1;
        const MapAccessPackedCode &code = codeTable->table[symbol & 0xffff];
        /* the code and the entry's extra bits are written as one group */
        uint32_t value = (static_cast<uint32_t>(code.code) << entry.bits) | (entry.base | lowBit);
        AddBits(entry.bits + code.length, value);
    } else {
        uint32_t extraIndex = (matchLengthMinusFour - kMediumMatchLimit) >> 5;
        const MatchEntry &entry = MatchEntries()[extraIndex];
        uint16_t symbol = static_cast<uint16_t>(entry.symbol + 4);
        EmitSymbol(symbol);
        uint32_t value = (static_cast<uint32_t>(entry.base) << 4) | ((matchLengthMinusFour - kMediumMatchLimit) & 0x1f);
        AddBits(entry.bits + 4, value);
    }

    EmitDistance(distanceValue);
}

/* 0x19C050C0 (thiscall, ret 8). The listing: accumulator |= value << (32 - bits - length); bits += length; two bytes when
 * bits reach 16 */
void MapAccessPackedEncoder::AddBits(int32_t length, uint32_t value)
{
    accumulator |= value << ((32 - bits - length) & 31);
    bits += length;
    if (bits >= 16)
        FlushTwoBytes();
}

/* 0x19C05130 (thiscall, ret 0; returns out - outBase). The end symbol is counted and written, then the accumulator's bits go
 * out a byte at a time (while more than 0 bits remain; the bit count may end below zero, as in the listing) */
int32_t MapAccessPackedEncoder::Finish()
{
    --*blockLeft;
    if (*blockLeft <= 0)
        WriteBlockHeader();
    counts[kEndSymbolIndex] += 1;
    const MapAccessPackedCode &code = codeTable->table[kEndSymbolIndex];
    AddBits(code.length, code.code);

    while (bits > 0) {
        *out = static_cast<uint8_t>(accumulator >> 24);
        out++;
        accumulator <<= 8;
        bits -= 8;
    }
    return static_cast<int32_t>(out - outBase);
}

/* the symbol's header check, count, code and bits (the listing's inline copy of this in 0x19C04DB0 and 0x19C05130) */
void MapAccessPackedEncoder::EmitSymbol(uint32_t symbol)
{
    --*blockLeft;
    if (*blockLeft <= 0)
        WriteBlockHeader();
    counts[symbol & 0xffff] += 1;
    const MapAccessPackedCode &code = codeTable->table[symbol & 0xffff];
    AddBits(code.length, code.code);
}

/* the distance (listing 0x19C04DB0 after the symbols): the slot is distance >> 9, its entry gives the extra bit count
 * (bits + 9 in all) and the code; the value is the code << 9 with the low 9 bits of the distance. Written as one group
 * when it fits in 16 bits, else as its top bits and then its low 16 bits. */
void MapAccessPackedEncoder::EmitDistance(uint32_t distanceValue)
{
    uint32_t slot = distanceValue >> 9;
    const DistanceEntry &entry = DistanceEntries()[slot];
    uint32_t value = (static_cast<uint32_t>(entry.code) << 9) | (distanceValue & 0x1ff);
    int32_t total = entry.bits + 9;
    if (total <= 16) {
        AddBits(total, value);
    } else {
        AddBits(total - 16, value >> 16);
        AddBits(16, value & 0xffff);
    }
}

/* 0x19C04F71: two bytes of the accumulator (high byte, then the next one), the accumulator moves 16 bits */
void MapAccessPackedEncoder::FlushTwoBytes()
{
    out[0] = static_cast<uint8_t>(accumulator >> 24);
    out[1] = static_cast<uint8_t>(accumulator >> 16);
    out += 2;
    bits -= 16;
    accumulator <<= 16;
}

/* 0x19C04BB0 (thiscall, ret 0). The listing: blockLeft = 2, then the usual decrement and check (the header is written
 * again only when blockLeft is not positive, which the counter never is here); counts[0x110]++; the code of symbol 0x110
 * is written; the code lengths come from 0x19C048B0 into 16 dwords; then for each length, the unary delta
 * (length - previous + 1) is written as the value 1 in that many bits (previous starts at 0). */
void MapAccessPackedEncoder::WriteBlockHeader()
{
    *blockLeft = 2;
    --*blockLeft;
    if (*blockLeft <= 0)
        WriteBlockHeader();
    counts[kPackedNewTable] += 1;
    const MapAccessPackedCode &newTableCode = codeTable->table[kPackedNewTable];
    AddBits(newTableCode.length, newTableCode.code);

    int32_t lengths[16];
    reinterpret_cast<CodeLengthsFunction>(kCodeLengthsAddress)(codeTable, lengths);
    int32_t previous = 0;
    for (int index = 0; index < 16; index++) {
        int32_t delta = lengths[index] - previous + 1;
        AddBits(delta, 1);
        previous = lengths[index];
    }
}

/* 0x19C04CE0 (thiscall, ret 8). The listing: for each byte, blockLeft is decremented (the header when it is not positive),
 * the byte's count is incremented and its code is written. The same as EmitSymbol with the byte as the symbol. */
void MapAccessPackedEncoder::EmitLiterals(const uint8_t *src, uint32_t count)
{
    for (uint32_t index = 0; index < count; index++)
        EmitSymbol(src[index]);
}


/* ---- thunks: original calling convention and ret N ---- */

void CC_THISCALL S4R_MapAccessPackedEncoder_EmitRun(engine::mapaccess::MapAccessPackedEncoder *self, const uint8_t *literals,
                                                    uint32_t literalCount, uint32_t matchLengthMinusFour, uint32_t distanceValue)
{
    self->EmitRun(literals, literalCount, matchLengthMinusFour, distanceValue);
    S4R_NO_TAIL_JUMP();
}

engine::mapaccess::MapAccessPackedEncoder *CC_THISCALL S4R_MapAccessPackedEncoder_AddBits(engine::mapaccess::MapAccessPackedEncoder *self, int32_t length, uint32_t value)
{
    /* the listing leaves eax = this (it only reads its fields through eax) */
    self->AddBits(length, value);
    S4R_NO_TAIL_JUMP();
    return self;
}

int32_t CC_THISCALL S4R_MapAccessPackedEncoder_Finish(engine::mapaccess::MapAccessPackedEncoder *self)
{
    int32_t result = self->Finish();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19C04BB0: MapAccessPackedEncoder::WriteBlockHeader (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessPackedEncoder_WriteBlockHeader(engine::mapaccess::MapAccessPackedEncoder *self)
{
    self->WriteBlockHeader();
    S4R_NO_TAIL_JUMP();
}

/* 0x19C04CE0: MapAccessPackedEncoder::EmitLiterals (thiscall, ret 8) */
void CC_THISCALL S4R_MapAccessPackedEncoder_EmitLiterals(engine::mapaccess::MapAccessPackedEncoder *self, const uint8_t *src,
                                                         uint32_t count)
{
    self->EmitLiterals(src, count);
    S4R_NO_TAIL_JUMP();
}

} /* namespace mapaccess */
} /* namespace engine */
