/*
 * MapAccessPackedDecoder.cpp - the packed format's decoder object as MapAccess.dll has it (engine::mapaccess::
 * MapAccessPackedDecoder, header MapAccessPackedDecoder.hpp). Listings: 0x19C052D0 (Construct), 0x19C05340 (Destruct),
 * 0x19C053A0 (Decode), 0x19C05200 (Table::Construct), 0x19C05270 (Table::Destruct). The algorithm is the one of
 * io::PackedDecoder::Decode (the exe's copy, checked against the original): 4-bit group selection, the sorted symbols,
 * the literals, the new table (0x110: the symbols sorted by count with MapAccessModel::Rescale, then the 16 groups from the
 * unary bit counts) and the matches (a length with extra bits, a 3-bit slot with its extra bits and 9 low bits of distance).
 * The failure paths of the listing are kept: a read past the input sets the bit count to zero (where the listing does).
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessMemory.hpp"
#include "engine/mapaccess/MapAccessModel.hpp"
#include "engine/mapaccess/MapAccessPackedSymbol.hpp"
#include "engine/mapaccess/MapAccessPackedDecoder.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the tables of the DLL image: the first code table (the groups and the sorted symbols of a new block's start) */
const uintptr_t kFirstGroupsAddress = 0x19C09960;
const uintptr_t kFirstSortedAddress = 0x19C099E0;
/* the length extras (8-byte entries by symbol) and the distance extras (8-byte entries by slot) */
const uintptr_t kLengthExtrasAddress = 0x19C093C8;
const uintptr_t kDistanceExtrasAddress = 0x19C09C48;
/* the size of the first sorted symbols (0x89 dwords, the listing's rep movsd) and of the groups (0x20 dwords) */
const uint32_t kFirstSortedDwords = 0x89;
const uint32_t kFirstGroupDwords = 0x20;
/* the window's tail that the constructor zeroes (0x40 dwords at window + 0xFF00) */
const uint32_t kWindowTailOffset = 0xFF00;
const uint32_t kWindowTailBytes = 0x100;

const MapAccessPackedDecoder::Extra *LengthExtras()
{
    return reinterpret_cast<const MapAccessPackedDecoder::Extra *>(kLengthExtrasAddress);
}

const MapAccessPackedDecoder::Extra *DistanceExtras()
{
    return reinterpret_cast<const MapAccessPackedDecoder::Extra *>(kDistanceExtrasAddress);
}

/* the table's model (MapAccessModel at the table: its counts are the table's counts) */
MapAccessModel *ModelOf(MapAccessPackedDecoder::Table *table)
{
    return reinterpret_cast<MapAccessModel *>(table);
}

/* copies count bytes of the window at source (wrapping at 0x10000) to dst (the listing's copies at 0x19C05893 and 0x19C058F7) */
void CopyFromWindow(const uint8_t *window, uint32_t source, uint8_t *dst, uint32_t count)
{
    if (source + count <= 0x10000) {
        for (uint32_t i = 0; i < count; i++)
            dst[i] = window[source + i];
    } else {
        uint32_t first = 0x10000 - source;
        for (uint32_t i = 0; i < first; i++)
            dst[i] = window[source + i];
        for (uint32_t i = 0; i < count - first; i++)
            dst[first + i] = window[i];
    }
}

/* copies count bytes from src to the window at position (wrapping at 0x10000) (the listing's copies at 0x19C05974) */
void CopyToWindow(uint8_t *window, uint32_t position, const uint8_t *src, uint32_t count)
{
    uint32_t start = position & 0xffff;
    if (start + count <= 0x10000) {
        for (uint32_t i = 0; i < count; i++)
            window[start + i] = src[i];
    } else {
        uint32_t first = 0x10000 - start;
        for (uint32_t i = 0; i < first; i++)
            window[start + i] = src[i];
        for (uint32_t i = 0; i < count - first; i++)
            window[i] = src[first + i];
    }
}

} /* namespace */

/* 0x19C05200 (thiscall, ret 0; returns this). The listing: AllocateCounts on this (0x19C04690), sorted = operator new(0x224)
 * with the first table's symbols (0x89 dwords from 0x19C099E0), the groups (0x20 dwords from 0x19C09960) */
MapAccessPackedDecoder::Table *MapAccessPackedDecoder::Table::Construct()
{
    ModelOf(this)->AllocateCounts();
    sorted = static_cast<uint16_t *>(AllocateOperatorNew(kTableWordBytes));
    const uint32_t *firstSorted = reinterpret_cast<const uint32_t *>(kFirstSortedAddress);
    uint32_t *sortedDwords = reinterpret_cast<uint32_t *>(sorted);
    for (uint32_t i = 0; i < kFirstSortedDwords; i++)
        sortedDwords[i] = firstSorted[i];
    const uint32_t *firstGroups = reinterpret_cast<const uint32_t *>(kFirstGroupsAddress);
    for (uint32_t i = 0; i < kFirstGroupDwords; i++)
        groups[i] = firstGroups[i];
    return this;
}

/* 0x19C05270 (thiscall, ret 0): operator delete of the sorted symbols, then FreeCounts (0x19C046C0) */
void MapAccessPackedDecoder::Table::Destruct()
{
    FreeOperatorDelete(sorted);
    ModelOf(this)->FreeCounts();
}

/* 0x19C052D0 (thiscall, ret 0; returns this). The listing: the window (operator new(0x10000), its last 0x100 bytes zero),
 * position 0, the table (0x19C05200), the bit buffer empty */
MapAccessPackedDecoder *MapAccessPackedDecoder::Construct()
{
    window = static_cast<uint8_t *>(AllocateOperatorNew(kWindowBytes));
    for (uint32_t i = 0; i < kWindowTailBytes; i++)
        window[kWindowTailOffset + i] = 0;
    position = 0;
    table.Construct();
    bitCount = 0;
    bits = 0;
    return this;
}

/* 0x19C05340 (thiscall, ret 0): the table (0x19C05270), then operator delete of the window */
void MapAccessPackedDecoder::Destruct()
{
    table.Destruct();
    FreeOperatorDelete(window);
}

/* reads one byte of input into the bit buffer below the bits it holds (the listing's "or edx, byte << (24 - nbits)") */
void MapAccessPackedDecoder::AppendByte(const uint8_t *&cur)
{
    bits |= static_cast<uint32_t>(*cur) << ((24 - bitCount) & 31);
    bitCount += 8;
    cur++;
}

/* 0x19C053A0 (thiscall, ret 0x10; returns bool). See the header for the contract. */
bool MapAccessPackedDecoder::Decode(uint8_t *dstStart, int32_t *destinationLeft, const uint8_t *inStart, int32_t *inLeft)
{
    uint8_t *dst = dstStart;
    uint8_t *const dstEnd = dstStart + *destinationLeft;
    const uint8_t *cur = inStart;
    const uint8_t *const inEnd = inStart + *inLeft;
    bitCount = 0;

    for (;;) {
        /* the symbols: a literal goes out at once; the loop ends at a symbol of 0x100 or more */
        uint32_t symbol = 0;
        for (;;) {
            if (bitCount < 4) {
                if (cur >= inEnd) {
                    bitCount = 0;
                    return false;
                }
                AppendByte(cur);
            }
            int32_t remaining = bitCount - 4;
            uint32_t group = bits >> 28;
            bits <<= 4;
            bitCount = remaining;

            int32_t groupBits = static_cast<int32_t>(table.groups[2 * group]);
            uint32_t groupFirst = table.groups[2 * group + 1];
            if (groupBits == 0) {
                symbol = table.sorted[groupFirst];
            } else {
                if (remaining < groupBits) {
                    if (cur >= inEnd) {
                        bitCount = 0;
                        return false;
                    }
                    AppendByte(cur);
                }
                uint32_t value = bits >> ((32 - groupBits) & 31);
                bits <<= (groupBits & 31);
                bitCount -= groupBits;
                if (static_cast<int32_t>(value) < 0)
                    return false;
                uint32_t index = groupFirst + value;
                if (static_cast<int32_t>(index) >= static_cast<int32_t>(kPackedSymbolCount))
                    return false;
                symbol = table.sorted[index];
            }

            table.counts[symbol] += 1;
            if (symbol >= kPackedMatchLengthBase)
                break;
            if (dst >= dstEnd)
                return false;
            *dst++ = static_cast<uint8_t>(symbol);
            window[position & 0xffff] = static_cast<uint8_t>(symbol);
            position++;
        }

        if (symbol == kPackedNewTable) {
            /* a new table: the counts sorted (Rescale halves them), the first 0x112 symbols in that order, then the groups */
            uint32_t pairs[kPackedSymbolCount];
            ModelOf(&table)->Rescale(pairs);
            for (uint32_t i = 0; i < kPackedSymbolCount; i++)
                table.sorted[i] = static_cast<uint16_t>(pairs[i]);

            uint32_t lengthAccumulator = 0;
            uint32_t baseAccumulator = 0;
            for (uint32_t group = 0; group < kGroupCount; group++) {
                uint32_t delta = 0;
                for (;;) {
                    if (bitCount < 1) {
                        if (cur >= inEnd) {
                            bitCount = 0;
                            break;
                        }
                        AppendByte(cur);
                    }
                    uint32_t top = bits;
                    bits = top << 1;
                    bitCount -= 1;
                    if (static_cast<int32_t>(top) < 0)
                        break;
                    delta++;
                }
                lengthAccumulator += delta;
                table.groups[2 * group] = lengthAccumulator;
                table.groups[2 * group + 1] = baseAccumulator;
                baseAccumulator += 1u << (lengthAccumulator & 31);
            }
            continue;
        }

        if (symbol == kPackedEnd) {
            if (destinationLeft != nullptr)
                *destinationLeft -= static_cast<int32_t>(dst - dstStart);
            if (inLeft != nullptr)
                *inLeft -= static_cast<int32_t>(cur - inStart);
            return true;
        }

        /* a match: its length (a short symbol, or the length code with extra bits) */
        int32_t length;
        if (symbol < kPackedLongLengthBase) {
            length = static_cast<int32_t>(symbol) - kPackedMatchLengthBase;
        } else {
            const Extra &lengthExtra = LengthExtras()[symbol];
            int32_t extraBits = lengthExtra.bits;
            if (bitCount < extraBits) {
                if (cur >= inEnd) {
                    bitCount = 0;
                    return false;
                }
                AppendByte(cur);
            }
            uint32_t extra = bits >> ((32 - extraBits) & 31);
            bits <<= (extraBits & 31);
            bitCount -= extraBits;
            if (static_cast<int32_t>(extra) < 0)
                return false;
            length = lengthExtra.base + static_cast<int32_t>(extra);
        }

        /* the distance: a 3-bit slot, the slot's extra bits (the first 8 as a byte, the rest as one read) and 9 low bits */
        if (bitCount < 3) {
            if (cur >= inEnd) {
                bitCount = 0;
                return false;
            }
            AppendByte(cur);
        }
        int32_t afterSlot = bitCount - 3;
        uint32_t slot = bits >> 29;
        bits <<= 3;
        bitCount = afterSlot;

        const Extra &distanceExtra = DistanceExtras()[slot];
        int32_t shift = distanceExtra.bits + 9;
        uint32_t extra = 0;
        if (shift > 8) {
            shift -= 8;
            if (afterSlot < 8) {
                if (cur < inEnd) {
                    AppendByte(cur);
                    extra = bits;
                    bits = extra << 8;
                    extra >>= 24;
                    bitCount -= 8;
                } else {
                    bitCount = 0;
                    extra = 0xFFFFFFFFu;
                }
            } else {
                extra = bits;
                bits = extra << 8;
                extra >>= 24;
                bitCount -= 8;
            }
            extra <<= (shift & 31);
        }

        if (bitCount < shift) {
            if (cur >= inEnd) {
                bitCount = 0;
                return false;
            }
            AppendByte(cur);
        }
        uint32_t extension = bits >> ((32 - shift) & 31);
        bits <<= (shift & 31);
        bitCount -= shift;
        if (static_cast<int32_t>(extension) < 0)
            return false;
        uint32_t distance = (extension | extra) + static_cast<uint32_t>(distanceExtra.base) * 0x200u;

        /* the copy: the window's bytes (a copy that overlaps its own output repeats the first distance bytes) */
        uint32_t copyLength = static_cast<uint32_t>(length) + 4;
        /* the listing's pointer compare (unsigned, ja), not a length of dstEnd - dst: a negative *destinationLeft still fails */
        if (reinterpret_cast<uintptr_t>(dst) + copyLength > reinterpret_cast<uintptr_t>(dstEnd))
            return false;
        uint32_t source = (position - distance) & 0xffff;
        if (copyLength < distance) {
            CopyFromWindow(window, source, dst, copyLength);
        } else {
            CopyFromWindow(window, source, dst, distance);
            for (uint32_t i = 0; i < copyLength - distance; i++)
                dst[distance + i] = dst[i];
        }
        CopyToWindow(window, position, dst, copyLength);
        position += copyLength;
        dst += copyLength;
    }
}


/* ---- thunks: original calling convention and ret N ---- */

engine::mapaccess::MapAccessPackedDecoder::Table *CC_THISCALL S4R_MapAccessPackedDecoderTable_Construct(
    engine::mapaccess::MapAccessPackedDecoder::Table *self)
{
    engine::mapaccess::MapAccessPackedDecoder::Table *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_MapAccessPackedDecoderTable_Destruct(engine::mapaccess::MapAccessPackedDecoder::Table *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

engine::mapaccess::MapAccessPackedDecoder *CC_THISCALL S4R_MapAccessPackedDecoder_Construct(engine::mapaccess::MapAccessPackedDecoder *self)
{
    engine::mapaccess::MapAccessPackedDecoder *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_MapAccessPackedDecoder_Destruct(engine::mapaccess::MapAccessPackedDecoder *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_MapAccessPackedDecoder_Decode(engine::mapaccess::MapAccessPackedDecoder *self, uint8_t *dst,
                                                       int32_t *destinationLeft, const uint8_t *in, int32_t *inLeft)
{
    /* the listing leaves 0 or 1 in the whole eax (xor eax, eax; mov eax, 1), and the wrapper 0x19C030F0 passes it on */
    const uint32_t result = self->Decode(dst, destinationLeft, in, inLeft) ? 1u : 0u;
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace mapaccess */
} /* namespace engine */
