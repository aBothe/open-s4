/**
 * @file PackedDecoder.cpp
 * @brief io (class PackedDecoder, guessed name; the decoder of the packed format)
 * @details
 *   `src/io/PackedDecoder.cpp` / `.hpp`
 *   the decoder of the packed format (see "Packed format"): the object (0x589230 / 0x5A0C10, its destructor 0x589270 / 0x5A0C80), the core 0x5A0CE0 (through its wrapper 0x589250, with the out-parameters), the driver 0x59DD00 (the archive key first when the record is encrypted) and the record checksum 0x59EA20 (`S4R_RecordChecksum`, see ChunkRecord.cpp). Checked: 292 cases against the original (`build.cmd test`, `S4REBUILD_DECTEST=1`); the save of the original game loads through it in the rebuilt game (Romans 1). The per-file read of the archive (0x59DB70) is CLibraryArchive::ReadEntry.
 */

/*
 * PackedDecoder.cpp - the packed format's decoder (io/PackedDecoder.hpp): the object (0x589230 / 0x5A0C10, 0x589270 /
 * 0x5A0C80), the driver (0x59DD00: the archive's key when the record is encrypted, then the decode) and the core
 * (0x5A0CE0). The model is the encoder's (io/PackedEncoder.cpp): every decoded symbol counts (the counts are the
 * table's), symbol 272 starts a new table (the 16 groups from the unary code lengths, the counts sorted), and 273 ends
 * the block. The table data are read from the binary (0x667B60, 0x667BE0 the first table, 0x6675C8 and 0x667E48 the
 * length and distance codes).
 *
 * The per-file read of the archive is 0x59DB70 (CLibraryArchive::ReadEntry); it checks the record with the checksum 0x59EA20,
 * the same CRC-16 as the chunk records (S4R_RecordChecksum). The loader's file reads call the driver through 0x59DD00.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/PackedDecoder.hpp"
#include "io/PackedEncoder.hpp"
#include "io/Cipher.hpp"

using io::PackedDecoder;
using io::PackedEncoder;

namespace io {

namespace {

#define PK_FIRST_GROUPS  ((const uint32_t *)EXE_ADDRESS(0x00667B60))   /* 32 dwords: the 16 groups of the first table */
#define PK_FIRST_SORTED  ((const uint32_t *)EXE_ADDRESS(0x00667BE0))   /* 137 dwords (274 words): the symbols of the first table */
#define PK_LEN_BITS      ((const int32_t *)EXE_ADDRESS(0x006675C8))    /* 8-byte entries by symbol: extra bits (i32) +0 */
#define PK_LEN_BASE      ((const int32_t *)EXE_ADDRESS(0x006675CC))    /* the same entries: base (i32) +4 */
#define PK_DIST_BITS     ((const int32_t *)EXE_ADDRESS(0x00667E48))    /* 8-byte entries by slot: extra bits (i32) +0 */
#define PK_DIST_BASE     ((const int32_t *)EXE_ADDRESS(0x00667E4C))    /* the same entries: base (i32) +4 */

/* copies n bytes of the window at src (wrapping at 0x10000) to dst */
void WindowToDst(const uint8_t *win, unsigned src, uint8_t *dst, unsigned n)
{
    if (src + n <= 0x10000) {
        for (unsigned i = 0; i < n; i++)
            dst[i] = win[src + i];
    } else {
        unsigned first = 0x10000 - src;
        for (unsigned i = 0; i < first; i++)
            dst[i] = win[src + i];
        for (unsigned i = 0; i < n - first; i++)
            dst[first + i] = win[i];
    }
}

/* copies n bytes from src to the window at pos (wrapping at 0x10000) */
void DstToWindow(uint8_t *win, uint32_t pos, const uint8_t *src, unsigned n)
{
    unsigned p = pos & 0xffff;
    if (p + n <= 0x10000) {
        for (unsigned i = 0; i < n; i++)
            win[p + i] = src[i];
    } else {
        unsigned first = 0x10000 - p;
        for (unsigned i = 0; i < first; i++)
            win[p + i] = src[i];
        for (unsigned i = 0; i < n - first; i++)
            win[i] = src[first + i];
    }
}

} /* namespace */

/* 0x589230 + 0x5A0C10 */
PackedDecoder *PackedDecoder::New() { return util::New<PackedDecoder>(); }

void PackedDecoder::Delete(PackedDecoder *self) { util::Delete(self); }

/* 0x5A0C10: the window (zeroed at its end), the counts (zero), the group table and the sorted symbols (the first
 * table), the bit buffer empty */
void PackedDecoder::Construct()
{
    window = util::NewBytes<uint8_t>(0x10000);
    for (unsigned i = 0xFF00; i < 0x10000; i++)
        window[i] = 0;
    pos = 0;

    counts = util::NewBytes<uint16_t>(0x224);
    for (unsigned i = 0; i < 0x224 / 4; i++)
        ((uint32_t *)counts)[i] = 0;
    for (unsigned i = 0; i < 32; i++)
        groups[i] = PK_FIRST_GROUPS[i];
    sorted = util::NewBytes<uint16_t>(0x224);
    for (unsigned i = 0; i < 0x224 / 4; i++)
        ((uint32_t *)sorted)[i] = PK_FIRST_SORTED[i];

    bits = 0;
    nbits = 0;
}

/* 0x5A0C80 + 0x5A0BB0 + 0x5A0000 */
void PackedDecoder::Destruct()
{
    util::Free(sorted);
    util::Free(counts);
    util::Free(window);
}

/* 0x5A0CE0: the symbols and matches until the end symbol 273. Each symbol is 4 bits of group and then the group's
 * bits (the group's first index plus those bits); the literals and the lengths count in the table; the matches take
 * a length (a code with extra bits) and a distance (a 3-bit slot, the extra bits and 9 low bits). */
bool PackedDecoder::Decode(uint8_t *dst0, unsigned size, const uint8_t *in, unsigned inLen, int *outLen, int *inLeft)
{
    uint8_t *dst = dst0;
    uint8_t *const dstEnd = dst0 + size;
    const uint8_t *cur = in;
    const uint8_t *const inEnd = in + inLen;
    nbits = 0;

    for (;;) {
        int sym = 0;
        /* the symbols: literals go out at once; the loop ends at a symbol above 255 */
        for (;;) {
            if (nbits < 4) {
                if (cur >= inEnd)
                    return false;
                bits |= (uint32_t)*cur << ((24 - nbits) & 31);
                nbits += 8;
                cur++;
            }
            int n4 = nbits - 4;
            uint32_t g = bits >> 28;
            bits <<= 4;
            nbits = n4;
            int32_t len = (int32_t)groups[2 * g];
            if (len == 0) {
                sym = sorted[groups[2 * g + 1]];
            } else {
                if (n4 < len) {
                    if (cur >= inEnd)
                        return false;
                    bits |= (uint32_t)*cur << ((24 - n4) & 31);
                    nbits = n4 + 8;
                    cur++;
                }
                uint32_t v = bits >> ((32 - len) & 31);
                bits <<= (len & 31);
                nbits -= len;
                if ((int32_t)v < 0)
                    return false;
                unsigned ix = groups[2 * g + 1] + v;
                if (ix > 0x111)
                    return false;
                sym = sorted[ix];
            }
            counts[sym] += 1;
            if (sym > 0xff)
                break;
            if (dst >= dstEnd)
                return false;
            *dst++ = (uint8_t)sym;
            window[pos & 0xffff] = (uint8_t)sym;
            pos++;
        }

        if (sym == 0x110) {
            /* a new table: the symbols sorted by count, then the 16 groups from their unary bit counts */
            uint16_t pairs[0x448 / 2];
            PackedCountsSort(counts, pairs);
            for (int i = 0; i < 0x112; i++)
                sorted[i] = pairs[2 * i];
            unsigned lenAcc = 0;
            unsigned baseAcc = 0;
            for (int grp = 0; grp < 16; grp++) {
                unsigned delta = 0;
                for (;;) {
                    if (nbits <= 0) {
                        if (cur >= inEnd) {
                            nbits = 0;
                            break;
                        }
                        bits |= (uint32_t)*cur << ((24 - nbits) & 31);
                        nbits += 8;
                        cur++;
                    }
                    uint32_t top = bits;
                    bits = top << 1;
                    nbits--;
                    if ((int32_t)top < 0)
                        break;
                    delta++;
                }
                lenAcc += delta;
                groups[2 * grp] = lenAcc;
                groups[2 * grp + 1] = baseAcc;
                baseAcc += 1u << (lenAcc & 31);
            }
            continue;
        }
        if (sym == 0x111) {
            if (outLen)
                *outLen = (int)(dstEnd - dst);
            if (inLeft)
                *inLeft = (int)(inEnd - cur);
            return true;
        }

        /* a match: the length, then the distance */
        int32_t len;
        if (sym < 0x108) {
            len = sym - 0x100;
        } else {
            int32_t eb = PK_LEN_BITS[2 * sym];
            int32_t ebase = PK_LEN_BASE[2 * sym];
            int n = nbits;
            if (n < eb) {
                if (cur >= inEnd)
                    return false;
                bits |= (uint32_t)*cur << ((24 - n) & 31);
                nbits = n + 8;
                cur++;
            }
            uint32_t ext = bits >> ((32 - eb) & 31);
            bits <<= (eb & 31);
            nbits -= eb;
            if ((int32_t)ext < 0)
                return false;
            len = ebase + (int32_t)ext;
        }

        if (nbits < 3) {
            if (cur >= inEnd)
                return false;
            bits |= (uint32_t)*cur << ((24 - nbits) & 31);
            nbits += 8;
            cur++;
        }
        int nAfter3 = nbits - 3;
        uint32_t slot = bits >> 29;
        bits <<= 3;
        nbits = nAfter3;
        uint32_t extra = 0;
        int32_t db = PK_DIST_BITS[2 * slot];
        int shift = db + 1;
        if (nAfter3 < 8) {
            if (cur < inEnd) {
                bits |= (uint32_t)*cur << ((24 - nAfter3) & 31);
                nbits = nAfter3 + 8;
                cur++;
                extra = bits;
                bits = extra << 8;
                extra >>= 24;
                nbits -= 8;
            } else {
                nbits = 0;
                extra = 0xFFFFFFFFu;
            }
        } else {
            extra = bits;
            bits = extra << 8;
            extra >>= 24;
            nbits -= 8;
        }
        extra <<= (shift & 31);

        if (nbits < shift) {
            if (cur >= inEnd)
                return false;
            bits |= (uint32_t)*cur << ((24 - nbits) & 31);
            nbits += 8;
            cur++;
        }
        uint32_t ext2 = bits >> ((32 - shift) & 31);
        bits <<= (shift & 31);
        nbits -= shift;
        if ((int32_t)ext2 < 0)
            return false;
        uint32_t dist = (ext2 | extra) + (uint32_t)PK_DIST_BASE[2 * slot] * 0x200u;

        unsigned L = (unsigned)len + 4;
        if (dst + L > dstEnd)
            return false;
        unsigned src = (pos - dist) & 0xffff;
        if ((int)L < (int)dist) {
            WindowToDst(window, src, dst, L);
        } else {
            /* overlapping: the first dist bytes come from the window, the rest repeats the output */
            WindowToDst(window, src, dst, dist);
            for (unsigned i = 0; i < L - dist; i++)
                dst[dist + i] = dst[i];
        }
        DstToWindow(window, pos, dst, L);
        pos += L;
        dst += L;
    }
}

} /* namespace io */

/* 0x59DD00: the record of the archive (archive != 0: its bytes are encrypted with the archive's key first); the
 * decoded size is the size asked for, or 0 when the data is bad */
unsigned CC_STDCALL S4R_PackedDecodeDriver(uint8_t *dst, unsigned size, const uint8_t *src, unsigned srcLen, unsigned archive)
{
    if (archive)
        S4R_ArchiveDecrypt((void *)src, (int)srcLen);
    io::PackedDecoder *dec = io::PackedDecoder::New();
    bool ok = dec->Decode(dst, size, src, srcLen);
    io::PackedDecoder::Delete(dec);
    return ok ? size : 0;
}

/* 0x589250: the wrapper of the core, called by the chunk reader (0x404600) and by other readers of the packed records.
 * The sizes come in through the pointers (the room in dst, the bytes in in) and go back as the remainders. */
int CC_CDECL S4R_PackedDecoder_Core(io::PackedDecoder *self, uint8_t *dst, int *outLen, const uint8_t *in, int *inLen)
{
    return self->Decode(dst, (unsigned)*outLen, in, (unsigned)*inLen, outLen, inLen) ? 1 : 0;
}

io::PackedDecoder *CC_CDECL S4R_PackedDecoder_New() { return io::PackedDecoder::New(); }

void CC_CDECL S4R_PackedDecoder_Delete(io::PackedDecoder *self) { io::PackedDecoder::Delete(self); }
