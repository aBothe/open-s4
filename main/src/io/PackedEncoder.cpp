/**
 * @file PackedEncoder.cpp
 * @brief io (class PackedEncoder, guessed name; the state of the packed format's encoder)
 * @details
 *   `src/io/PackedEncoder.cpp` / `.hpp`
 *   the encoder of the packed format (see "Packed format"): the state (0x5891C0, 0x59F300, 0x59F390, 0x589210), the block writer (0x59F410, through the wrapper 0x5891F0), the literal and match emitters (0x5A0620, 0x5A06F0), the bit writer (0x5A0A00), the header (0x5A04F0), the code assignment (0x5A01F0), the counts (0x5A00D0), the shell sort (0x5A0010) and the flush (0x5A0A70). Checked: 177 inputs packed identically to the original's compressor (`build.cmd test`, `S4REBUILD_ENCTEST=1`); the save files load in the rebuilt and the original game (Romans 1, Vikings 1).
 */

/*
 * PackedEncoder.cpp - the packed format's encoder (io/PackedEncoder.hpp): the state (0x5891C0, 0x59F300, 0x59F390,
 * 0x589210), the block writer (0x59F410: a hash-chain match finder with one candidate per hash, lazy matching, a
 * 64 KB window), the literal and match emitters (0x5A0620, 0x5A06F0), the bit writer (0x5A0A00), the header with the
 * code lengths (0x5A04F0), the code assignment (0x5A01F0), the counts (0x5A00D0), the shell sort (0x5A0010) and the
 * final flush (0x5A0A70). The decoder shares the sort and the counts with the original's loader, not rebuilt here.
 *
 * The tables are copies of the original's (the default code table at 0x667260, the length codes at
 * 0x6676A8, the distance codes at 0x667760). The translation follows the disassembly: the decompiler's view of the
 * stack context of Block is wrong in places (the context lives on Block's stack), so the field names come from the
 * register uses of the helpers.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/PackedEncoder.hpp"
#include <string.h>

using io::PackedEncoder;
using io::PackedCode;
using io::PackedCodeTable;
using io::PackedBits;

namespace io {

namespace {

/* the default code table (0x667260 of the original): one dword per symbol, the code in the high half and its length in the
   low half. Kept as runs of consecutive codes of one length; as a plain table its dwords read like exe addresses */
struct CodeRun {
    uint16_t count;
    uint16_t length;
    uint16_t firstCode;
};
constexpr CodeRun kDefaultCodeRuns[11] = {
    {1, 7, 0x014}, {31, 8, 0x030}, {1, 7, 0x015}, {15, 8, 0x04F},
    {1, 7, 0x016}, {114, 8, 0x05E}, {92, 9, 0x1A0}, {1, 7, 0x017},
    {4, 6, 0x000}, {12, 7, 0x008}, {2, 9, 0x1FC},
};

void FillDefaultCodes(uint32_t *table)
{
    for (const CodeRun &run : kDefaultCodeRuns) {
        for (unsigned i = 0; i < run.count; ++i)
            *table++ = static_cast<uint32_t>(run.firstCode + i) << 16 | run.length;
    }
}

struct LenEntry {
    unsigned sym;
    int      bits;
    unsigned base;
};

/* the length codes (0x6676A8 of the original): {symbol, extra bits, base} */
constexpr LenEntry kLengthEntries[15] = {
    {264, 1, 0}, {265, 2, 0}, {265, 2, 2}, {266, 3, 0}, {266, 3, 2},
    {266, 3, 4}, {266, 3, 6}, {267, 4, 0}, {267, 4, 2}, {267, 4, 4},
    {267, 4, 6}, {267, 4, 8}, {267, 4, 10}, {267, 4, 12}, {267, 4, 14},
};

inline LenEntry LenAt(unsigned k) { return kLengthEntries[k]; }

/* the distance codes by slot (0x667760 of the original) */
struct DistanceCode {
    int32_t  bits;
    uint16_t code;
};
constexpr DistanceCode kDistanceEntries[128] = {
    {3, 0}, {3, 1}, {4, 4}, {4, 5}, {5, 12}, {5, 13}, {5, 14}, {5, 15},
    {6, 32}, {6, 33}, {6, 34}, {6, 35}, {6, 36}, {6, 37}, {6, 38}, {6, 39},
    {7, 80}, {7, 81}, {7, 82}, {7, 83}, {7, 84}, {7, 85}, {7, 86}, {7, 87},
    {7, 88}, {7, 89}, {7, 90}, {7, 91}, {7, 92}, {7, 93}, {7, 94}, {7, 95},
    {8, 192}, {8, 193}, {8, 194}, {8, 195}, {8, 196}, {8, 197}, {8, 198}, {8, 199},
    {8, 200}, {8, 201}, {8, 202}, {8, 203}, {8, 204}, {8, 205}, {8, 206}, {8, 207},
    {8, 208}, {8, 209}, {8, 210}, {8, 211}, {8, 212}, {8, 213}, {8, 214}, {8, 215},
    {8, 216}, {8, 217}, {8, 218}, {8, 219}, {8, 220}, {8, 221}, {8, 222}, {8, 223},
    {9, 448}, {9, 449}, {9, 450}, {9, 451}, {9, 452}, {9, 453}, {9, 454}, {9, 455},
    {9, 456}, {9, 457}, {9, 458}, {9, 459}, {9, 460}, {9, 461}, {9, 462}, {9, 463},
    {9, 464}, {9, 465}, {9, 466}, {9, 467}, {9, 468}, {9, 469}, {9, 470}, {9, 471},
    {9, 472}, {9, 473}, {9, 474}, {9, 475}, {9, 476}, {9, 477}, {9, 478}, {9, 479},
    {9, 480}, {9, 481}, {9, 482}, {9, 483}, {9, 484}, {9, 485}, {9, 486}, {9, 487},
    {9, 488}, {9, 489}, {9, 490}, {9, 491}, {9, 492}, {9, 493}, {9, 494}, {9, 495},
    {9, 496}, {9, 497}, {9, 498}, {9, 499}, {9, 500}, {9, 501}, {9, 502}, {9, 503},
    {9, 504}, {9, 505}, {9, 506}, {9, 507}, {9, 508}, {9, 509}, {9, 510}, {9, 511},
};

inline uint32_t Rol5(uint32_t x) { return (x << 5) | (x >> 27); }
/* a byte rotated as the original does: (b << 25) | (b >> 7) */
inline uint32_t Rot25(uint32_t b) { return (b << 25) | (b >> 7); }
/* the hash index of a 5-byte hash: 15 bits */
inline unsigned HashIndex(uint32_t h) { return (h * 0x343FDu + 0x269EC3u) >> 17; }

inline int Abs(int v) { return v < 0 ? -v : v; }

/* 0x5A0A10 part: the two bytes of a full accumulator go out (the flush of the original) */
void Flush2(PackedBits &c)
{
    c.out[0] = (uint8_t)(c.acc >> 24);
    c.out[1] = (uint8_t)(c.acc >> 16);
    c.out += 2;
    c.bits -= 16;
    c.acc <<= 16;
}

/* 0x5A0A00: n bits of value, most significant bit first */
void PutBits(PackedBits &c, int nbits, uint32_t value)
{
    c.acc |= value << ((32 - c.bits - nbits) & 31);
    c.bits += nbits;
    if (c.bits >= 16)
        Flush2(c);
}

/* 0x5A01F0: the code table of H from the counts: the symbols sorted by count are cut into 16 groups of 2^b
 * symbols (b = the group's bit count, chosen to match the average count), the last two groups by the cheapest cost.
 * Each symbol gets the length b + 4 and the code (group << b) | index. lens[0..15] receives the bit counts (sorted). */
void CodeAssign(PackedCodeTable *H, int *lens)
{
    uint16_t pairs[0x448 / 2];      /* 274 pairs (index, count) of words: the original's short[548] */
    int total = PackedCountsSort(H->counts, pairs);
    int placed = 0;                 /* symbols placed so far */
    int *lensCursor = lens - 1;     /* the last length stored; walks back when a new one is inserted in order */
    H->blockLeft = 0x1000;          /* the block counter (0x5A01F0 sets it) */
    int countsPlaced = 0;           /* the sum of the counts of the groups stored so far */
    int groupsStored = 0;
    int remGroups = 0x10;
    do {
        int groupBits = 0;          /* the group's bit count: its size is 1 << groupBits symbols */
        int symbolsCovered = 0;     /* symbols of the sorted list already counted for this group */
        int target = (total - countsPlaced) / remGroups;
        int previousGroupCount = 0; /* the count sum of the group one bit count smaller */
        int groupCount;
        for (;;) {
            int groupSize = 1 << (groupBits & 31);
            bool exceedsRange = 0x112 < groupSize + symbolsCovered + placed;
            if (exceedsRange)
                groupSize = 0x112 - placed;
            groupCount = previousGroupCount;
            if (symbolsCovered < groupSize) {
                int firstSymbol = symbolsCovered + placed;
                groupSize -= symbolsCovered;
                symbolsCovered += groupSize;
                for (int j = 0; j < groupSize; j++)
                    groupCount += (int16_t)pairs[(firstSymbol + j) * 2 + 1];
            }
            if (exceedsRange || groupBits > 7 || target < groupCount)
                break;
            groupBits++;
            previousGroupCount = groupCount;
        }
        if (groupBits != 0 && Abs(previousGroupCount - target) <= Abs(groupCount - target)) {
            groupBits--;
            groupCount = previousGroupCount;
        }
        int insertAt = groupsStored;
        if (remGroups < 0x10) {
            int *shiftCursor = lensCursor;
            do {
                if (*shiftCursor <= groupBits)
                    break;
                shiftCursor[1] = *shiftCursor;
                insertAt--;
                shiftCursor--;
            } while (0 < insertAt);
        }
        countsPlaced += groupCount;
        lens[insertAt] = groupBits;
        lensCursor++;
        placed += 1 << (groupBits & 31);
        groupsStored++;
        remGroups--;
    } while (2 < remGroups);

    /* the last two groups: the bit counts that cost least */
    int bestK = 0;
    int bestB = 0;
    int remCount = 0;               /* the count sum of the symbols from placed on */
    if (placed < 0x112) {
        for (int j = placed; j < 0x112; j++)
            remCount += (int16_t)pairs[j * 2 + 1];
    }
    int coveredCount = 0;           /* the symbols of the last two groups covered so far, as the stage-two cursor */
    int coveredCountTotal = 0;      /* the count sum of those symbols */
    /* stageTwoSize holds a group size (1 << candidateBits) at the top of the loop and the bit count b of the
     * remaining symbols after it is computed: the original reuses one slot for both */
    int stageTwoSize = 1;
    int candidateBits = 0;
    int cost = 0x7FFFFFFF;
    int remainingSymbols = placed + 1;
    while (remainingSymbols < 0x113) {
        if (coveredCount < stageTwoSize) {
            int firstSymbol = coveredCount + placed;
            int symbolCount = stageTwoSize - coveredCount;
            coveredCount += symbolCount;
            for (int j = 0; j < symbolCount; j++)
                coveredCountTotal += (int16_t)pairs[(firstSymbol + j) * 2 + 1];
        }
        stageTwoSize = 0;
        remainingSymbols = (0x112 - coveredCount) - placed;
        if (1 < remainingSymbols) {
            do {
                stageTwoSize++;
            } while ((1 << (stageTwoSize & 31)) < remainingSymbols);
        }
        int previousCost = cost;
        if (candidateBits < 9 && stageTwoSize < 9) {
            cost = (remCount - coveredCountTotal) * stageTwoSize + candidateBits * coveredCountTotal;
            if (previousCost <= cost)
                break;
            bestK = candidateBits;
            bestB = stageTwoSize;
        } else {
            cost = previousCost;
        }
        candidateBits++;
        stageTwoSize = 1 << (candidateBits & 31);
        remainingSymbols = stageTwoSize + coveredCount + placed;
    }

    int insertAt = 0xe;
    int *shiftCursor = lens + 0xd;
    do {
        if (*shiftCursor <= bestK)
            break;
        shiftCursor[1] = *shiftCursor;
        insertAt--;
        shiftCursor--;
    } while (0 < insertAt);
    lens[insertAt] = bestK;
    insertAt = 0xf;
    shiftCursor = lens + 0xe;
    do {
        if (*shiftCursor <= bestB)
            break;
        shiftCursor[1] = *shiftCursor;
        insertAt--;
        shiftCursor--;
    } while (0 < insertAt);
    lens[insertAt] = bestB;

    /* the code table: each group gets the symbols of its range */
    int rangeStart = 0;             /* the first sorted symbol of the group */
    int groupIndex = 0;
    do {
        uint32_t groupWord = (uint32_t)lens[groupIndex];
        int groupBits = (int)(groupWord & 0xff);
        int groupSize = 1 << (groupBits & 31);
        int symbolCount = 0x112 - rangeStart;
        if (groupSize < symbolCount)
            symbolCount = groupSize;
        for (int j = 0; j < symbolCount; j++) {
            uint16_t sym = pairs[(rangeStart + j) * 2];
            H->table[sym].len = (int16_t)((int16_t)groupWord + 4);
            H->table[sym].code = (uint16_t)(((unsigned)groupIndex << (groupBits & 31)) | (unsigned)j);
        }
        rangeStart += groupSize;
        groupIndex++;
    } while (groupIndex < 16);
}

/* 0x5A04F0: the header of a block: the end symbol 272, the code table, then the 16 code lengths as unary deltas;
 * the block counter is restarted (0x5A01F0 sets it to 0x1000) */
void Header(PackedBits &c)
{
    *c.left = 2;
    *c.left -= 1;
    if (*c.left <= 0)
        Header(c); /* the original's branch; not taken (the counter is 1 here) */
    c.counts[0x110] += 1;
    PackedCode e = c.code->table[0x110];
    PutBits(c, e.len, e.code);

    int lens[16];
    CodeAssign(c.code, lens);
    int prev = 0;
    for (int i = 0; i < 16; i++) {
        int v = lens[i];
        int delta = v - prev + 1;
        c.acc |= 1u << ((32 - c.bits - delta) & 31);
        c.bits += delta;
        if (c.bits >= 16)
            Flush2(c);
        prev = v;
    }
}

/* 0x5A0620: n literals (each: a count, a code from the table) */
void EmitLiterals(PackedBits &c, const uint8_t *data, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        unsigned sym = data[i];
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        c.acc |= (uint32_t)e.code << ((32 - c.bits - e.len) & 31);
        c.bits += e.len;
        if (c.bits > 15)
            Flush2(c);
    }
}

/* 0x5A06F0: the literals data[0..k) and then a match: len4 = length - 4, dist = the distance */
void EmitMatch(PackedBits &c, const uint8_t *data, unsigned k, unsigned len4, unsigned dist)
{
    EmitLiterals(c, data, k);
    if (len4 < 8) {
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        unsigned sym = (len4 + 0x100) & 0xffff;
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        c.acc |= (uint32_t)e.code << ((32 - c.bits - e.len) & 31);
        c.bits += e.len;
    } else if (len4 < 0x26) {
        LenEntry le = LenAt((len4 - 8) >> 1);
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        unsigned sym = le.sym;
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        int total = e.len + le.bits;
        uint32_t v = ((uint32_t)e.code << (le.bits & 31)) | (uint32_t)le.base | ((len4 - 8) & 1);
        c.acc |= v << ((32 - c.bits - total) & 31);
        c.bits += total;
    } else {
        LenEntry le = LenAt((len4 - 0x26) >> 5);
        unsigned sym = (le.sym + 4) & 0xffff;
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        PutBits(c, e.len, e.code);
        int nb = le.bits + 4;
        uint32_t v = ((uint32_t)le.base << 4) | ((len4 - 0x26) & 0x1f);
        c.acc |= v << ((32 - c.bits - nb) & 31);
        c.bits += nb;
    }
    if (c.bits > 15)
        Flush2(c);

    /* the distance: a code of its slot (dist >> 9) and the low 9 bits */
    unsigned slot = dist >> 9;
    int dbits = kDistanceEntries[slot].bits;
    uint32_t dcode = kDistanceEntries[slot].code;
    int nb = dbits + 9;
    if (nb < 0x11) {
        int b0 = c.bits;
        uint32_t v = (dcode << 9) | (dist & 0x1ff);
        c.acc |= v << ((32 - b0 - nb) & 31);
        c.bits = b0 + nb;
    } else {
        int b0 = c.bits;
        int first = dbits - 7;
        c.acc |= (dcode >> 7) << ((32 - b0 - first) & 31);
        c.bits = b0 + first;
        if (c.bits > 15)
            Flush2(c);
        c.bits += 16;
        uint32_t v = ((dcode << 9) & 0xffff) | (dist & 0x1ff);
        c.acc |= v << ((16 - (c.bits - 16)) & 31);
    }
    if (c.bits > 15)
        Flush2(c);
}

/* 0x5A0A70: the end symbol 273, the last bits are flushed (whole bytes); returns the bytes written */
unsigned Finish(PackedBits &c)
{
    *c.left -= 1;
    if (*c.left < 1)
        Header(c);
    c.counts[0x111] += 1;
    PackedCode e = c.code->table[0x111];
    c.acc |= (uint32_t)e.code << ((32 - c.bits - e.len) & 31);
    c.bits += e.len;
    if (c.bits > 15)
        Flush2(c);
    while (c.bits > 0) {
        *c.out = (uint8_t)(c.acc >> 24);
        c.out++;
        c.bits -= 8;
        c.acc <<= 8;
    }
    return (unsigned)(c.out - c.outBase);
}

/* the hash of the positions after a match (the insert loop of 0x59F410): N positions starting at p (the match's first
 * byte) get their heads; h is the rolling hash, updated */
void HashInsert(uint16_t *head, const uint8_t *p, int N, uint32_t pos, uint32_t &h)
{
    if (N < 1) {
        h = 0;
        return;
    }
    if (N < 0x401) {
        h = Rol5(Rot25(p[0]) ^ p[5] ^ h);
        for (int i = 0; i < N; i++) {
            head[HashIndex(h)] = (uint16_t)(pos + 1 + i);
            h = Rol5(Rot25(p[i + 1]) ^ p[i + 6] ^ h);
        }
    } else {
        h = 0;
        for (int j = 0; j < 5; j++)
            h = Rol5(h ^ p[N + 1 + j]);
    }
}

} /* namespace */

/* ---------- the state ---------- */

PackedEncoder *PackedEncoder::New() { return util::New<PackedEncoder>(); }

void PackedEncoder::Delete(PackedEncoder *self) { util::Delete(self); }

/* 0x59F300 */
void PackedEncoder::Construct()
{
    window = util::NewBytes<uint8_t>(0x10000);
    for (unsigned i = 0xFF00; i < 0x10000; i++)
        window[i] = 0;
    pos = 0;

    code.counts = util::NewBytes<uint16_t>(0x224);
    for (unsigned i = 0; i < 0x224 / 4; i++)
        ((uint32_t *)code.counts)[i] = 0;
    code.blockLeft = 0x1000;
    code.table = util::NewBytes<PackedCode>(0x448);
    FillDefaultCodes(reinterpret_cast<uint32_t *>(code.table));

    head = util::NewBytes<uint16_t>(0x10000);
    for (unsigned i = 0; i < 0x8000; i++)
        head[i] = 0xFFFF;
}

/* 0x59F390 */
void PackedEncoder::Destruct()
{
    util::Free(head);
    util::Free(code.table);
    util::Free(code.counts);
    util::Free(window);
}

/* ---------- the block writer (0x59F410) ---------- */

/* the window's copy: len bytes from src at pos (wrapping at 0x10000), pos advances */
static void WindowCopy(uint8_t *win, uint32_t &pos, const uint8_t *src, unsigned len)
{
    unsigned p = pos & 0xffff;
    if (p + len <= 0x10000) {
        for (unsigned i = 0; i < len; i++)
            win[p + i] = src[i];
    } else {
        unsigned first = 0x10000 - p;
        for (unsigned i = 0; i < first; i++)
            win[p + i] = src[i];
        for (unsigned i = 0; i < len - first; i++)
            win[i] = src[first + i];
    }
    pos += len;
}

unsigned PackedEncoder::Block(uint8_t *out, const uint8_t *in, unsigned n)
{
    PackedBits c;
    c.code = &code;
    c.counts = code.counts;
    c.left = &code.blockLeft;
    c.out = out;
    c.outBase = out;
    c.acc = 0;
    c.bits = 0;

    uint32_t h = 0;
    if (n > 4) {
        for (int i = 0; i < 5; i++)
            h = Rol5(h ^ in[i]);
    }

    const uint8_t *base = in;
    const uint8_t *end = in + n;
    for (;;) {
        int rem = (int)(end - base);
        if (rem < 5) {
            if (rem != 0) {
                WindowCopy(window, pos, base, (unsigned)rem);
                EmitLiterals(c, base, (unsigned)rem);
            }
            return Finish(c);
        }

        int lim = rem - 5;
        if (lim > 0x40)
            lim = 0x40;
        unsigned k = 0;
        unsigned lazyLen = 0, lazyK = 0, lazyCand = 0, lazyPos = 0;
        uint32_t lazyHash = 0;
        bool back = false;
        bool emitted = false;

        for (;;) {
            unsigned len = 0;
            unsigned idx = HashIndex(h);
            unsigned cand = head[idx];
            unsigned cur = pos & 0xffff;
            head[idx] = (uint16_t)pos;

            if (cand != 0xffff && cand != cur) {
                unsigned d = (cur - cand) & 0xffff;
                unsigned avail = (unsigned)(rem - (int)k);
                unsigned m = d < avail ? d : avail;
                unsigned lim2 = m < 0x209 ? m : 0x209;
                const uint8_t *src = base + k;
                unsigned wrapLen = 0x10000 - cand;
                len = lim2;
                if ((int)wrapLen < (int)lim2) {
                    bool found = false;
                    for (unsigned q = cand; q < 0x10000; q++) {
                        if (window[q] != src[q - cand]) {
                            len = q - cand;
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        int cnt2 = (int)lim2 - 0x10000 + (int)cand;
                        for (int j = 0; j < cnt2; j++) {
                            if (window[j] != src[j + wrapLen]) {
                                len = wrapLen + (unsigned)j;
                                break;
                            }
                        }
                    }
                } else {
                    for (unsigned j = 0; j < lim2; j++) {
                        if (window[(cand + j) & 0xffff] != src[j]) {
                            len = j;
                            break;
                        }
                    }
                }

                /* the match reaches the current position: extend it over the overlap */
                if (((cand + len) & 0xffff) == cur) {
                    int a = 0x209 - (int)len;
                    int b2 = (int)(rem - (int)len - (int)k);
                    int ext = a < b2 ? a : b2;
                    unsigned cnt3 = 0;
                    if (0 < ext) {
                        do {
                            if (src[cnt3] != src[cnt3 + len])
                                break;
                            cnt3++;
                        } while ((int)cnt3 < ext);
                    }
                    len += cnt3;
                }

                /* extend backwards into the literals before k */
                if (2 < (int)len) {
                    int kl = 0x209 - (int)len;
                    if ((int)k <= kl)
                        kl = (int)k;
                    unsigned d2 = (pos - cand) & 0xffff;
                    int p7 = (int)d2 - (int)len;
                    int W = 0x10000 - (int)d2;
                    int bkLim = kl;
                    if (p7 < bkLim)
                        bkLim = p7;
                    if (W < bkLim)
                        bkLim = W;
                    int bk = 0;
                    for (; bk < bkLim; bk++) {
                        unsigned q2 = (cand - 1 - (unsigned)bk) & 0xffff;
                        if (window[q2] != src[-1 - bk])
                            break;
                    }
                    if (bk > 0) {
                        k -= (unsigned)bk;
                        cand -= (unsigned)bk;
                        len += (unsigned)bk;
                        pos -= (unsigned)bk;
                        cur = pos & 0xffff;
                        h = 0;
                        for (int i = 0; i < 5; i++)
                            h = Rol5(h ^ base[k + i]);
                        back = true;
                    }
                }
            }

            if (3 < (int)lazyLen) {
                if ((int)lazyLen < (int)len) {
                    /* the current match is longer: the saved one turns into literals */
                    const uint8_t *s = base + k;
                    EmitMatch(c, base, k, len - 4, (cur - cand) & 0xffff);
                    int N = (int)len - 1;
                    if (rem - (int)k - 1 < N)
                        N = rem - (int)k - 1;
                    HashInsert(head, s, N, pos, h);
                    WindowCopy(window, pos, s, len);
                    base += k + len;
                } else {
                    /* the saved match is taken */
                    const uint8_t *s = base + lazyK;
                    pos = lazyPos;
                    uint32_t t = Rot25(s[0]) ^ s[5] ^ lazyHash;
                    EmitMatch(c, base, lazyK, lazyLen - 4, (lazyPos - lazyCand) & 0xffff);
                    int N2 = (int)lazyLen - 2;
                    if (rem - (int)lazyK - 2 < N2)
                        N2 = rem - (int)lazyK - 2;
                    if (N2 < 1) {
                        h = 0;
                    } else if (N2 < 0x401) {
                        uint32_t t2 = Rot25(s[1]) ^ s[6] ^ Rol5(t);
                        h = Rol5(t2);
                        for (int i = 0; i < N2; i++) {
                            head[HashIndex(h)] = (uint16_t)(pos + 2 + (unsigned)i);
                            h = Rol5(Rot25(s[2 + i]) ^ s[7 + i] ^ h);
                        }
                    } else {
                        h = 0;
                        for (int j = 0; j < 5; j++)
                            h = Rol5(h ^ s[N2 + 2 + j]);
                    }
                    WindowCopy(window, pos, s, lazyLen);
                    base += lazyK + lazyLen;
                }
                emitted = true;
                break;
            }
            if (3 < (int)len) {
                if (back) {
                    const uint8_t *s = base + k;
                    EmitMatch(c, base, k, len - 4, (cur - cand) & 0xffff);
                    int N = (int)len - 1;
                    if (rem - (int)k - 1 < N)
                        N = rem - (int)k - 1;
                    HashInsert(head, s, N, pos, h);
                    WindowCopy(window, pos, s, len);
                    base += k + len;
                    emitted = true;
                    break;
                }
                /* save the match as the lazy one */
                lazyPos = pos;
                lazyLen = len;
                lazyK = k;
                lazyCand = cand;
                lazyHash = h;
            }

            if ((int)lim < (int)(k + 1))
                break;
            uint8_t b = base[k];
            uint32_t pos0 = pos;
            h = Rol5(Rot25(b) ^ base[k + 5] ^ h);
            pos = pos0 + 1;
            window[pos0 & 0xffff] = b;
            k++;
        }

        if (!emitted) {
            if ((int)lazyLen < 4) {
                if (rem <= (int)k + 5 && rem < 0x41) {
                    unsigned cnt = (unsigned)(rem - (int)k);
                    WindowCopy(window, pos, base + k, cnt);
                    k = (unsigned)rem;
                }
                EmitLiterals(c, base, k);
                base += k;
            } else {
                EmitMatch(c, base, k, lazyLen - 4, (pos - lazyCand) & 0xffff);
                int N = (int)lazyLen - 1;
                if (rem - (int)k - 1 < N)
                    N = rem - (int)k - 1;
                HashInsert(head, base + k, N, pos, h);
                WindowCopy(window, pos, base + k, lazyLen);
                base += k + lazyLen;
            }
        }
    }
}

/* ---------- the hook entry points ---------- */

io::PackedEncoder *CC_CDECL S4R_PackedEncoder_New() { return io::PackedEncoder::New(); }

void CC_CDECL S4R_PackedEncoder_Delete(io::PackedEncoder *self) { io::PackedEncoder::Delete(self); }

void CC_FASTCALL S4R_PackedEncoder_Construct(io::PackedEncoder *self) { self->Construct(); }

void CC_FASTCALL S4R_PackedEncoder_Destruct(io::PackedEncoder *self) { self->Destruct(); }

unsigned CC_CDECL S4R_PackedBlock(io::PackedEncoder *self, uint8_t *out, const uint8_t *in, unsigned n)
{
    return self->Block(out, in, n);
}

unsigned CC_THISCALL S4R_PackedEncoder_Block(io::PackedEncoder *self, uint8_t *out, const uint8_t *in, unsigned n)
{
    return self->Block(out, in, n);
}

}
