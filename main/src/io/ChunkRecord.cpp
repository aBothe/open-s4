/**
 * @file ChunkRecord.cpp
 * @brief io (free functions of the chunk record)
 * @details
 *   the chunk record's helpers of the save files: the worst-case packed size (0x5891E0), the packing of a buffer in blocks of 4000000 bytes (0x404BE0, the rebuilt encoder), the record's encryption with the archive's key (0x404C90, the cipher's keystream, shared with `CBlockCipher::DecryptWithKey`) and the record's checksum (0x404DA0, a CRC-16 of the packed bytes over the table at 0xA34120, the two bytes swapped). Checked: only that they build and the hooks are installed; not yet run in the game (see the chunk record writer below).
 */

/*
 * ChunkRecord.cpp - the helpers of a chunk record of the save files (io/CMapFile.hpp, WriteChunk 0x404AF0):
 * the worst-case size of the packed block (0x5891E0), the packing of a buffer (0x404BE0, which runs the
 * encoder in blocks of 4000000 bytes), the record's encryption (0x404C90, the archive's key) and the record's
 * checksum (0x404DA0, a CRC-16 of the packed bytes, with the table of the CRC-32 at 0xA34120).
 *
 * The encoder itself (0x5891C0 the state, 0x5891F0 the block, 0x589210 the release, and 0x59F410 under them) is
 * still original: the encoder is the packed format's compressor (README "Packed format") and is called through
 * its original addresses here.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "io/CMapFile.hpp"
#include "io/Cipher.hpp"
#include "io/PackedEncoder.hpp"

using io::CMapFile;
using io::PackedEncoder;

#define CRC_TABLE  ((const uint32_t *)0x00A34120)                                        /* the CRC-32 table */

/* the block size of the original's loop (0x3D0900) */
static const unsigned kBlockSize = 4000000;

/* the key of the archive, also the key of the chunk records (0x62666C) */
static const char kChunkKey[] = "01234567890123456789";

/* 0x5891E0: the worst-case packed size of n bytes, plus 0x20 */
unsigned CC_CDECL S4R_PackedBound(unsigned n)
{
    return (n >> 1) + 0x20 + n;
}

/* 0x404BE0: packs n bytes of `in` into `out` (which must hold S4R_PackedBound(n) + 0x20 bytes). The input is
 * copied first into a buffer with 0x100 zero bytes after it (the encoder reads past the end), and the copy
 * is packed in blocks of 4000000 bytes; the packed bytes of the blocks follow each other. Returns the packed size. */
unsigned CC_CDECL S4R_PackedCompress(uint8_t *out, const uint8_t *in, unsigned n)
{
    uint8_t *copy = util::NewBytes<uint8_t>(n + 0x100);
    for (unsigned i = 0; i < n; i++)
        copy[i] = in[i];
    for (unsigned i = 0; i < 0x100; i++)
        copy[n + i] = 0;

    io::PackedEncoder *enc = io::PackedEncoder::New();
    unsigned packed = 0;
    unsigned off = 0;
    if (n != 0) {
        do {
            unsigned chunk = n - off;
            if (chunk > kBlockSize)
                chunk = kBlockSize;
            packed += enc->Block(out + packed, copy + off, chunk);
            off += kBlockSize;
        } while (off < n);
    }
    io::PackedEncoder::Delete(enc);
    game_delete(copy);
    return packed;
}

/* 0x404C90: the record is encrypted in place with the archive's key (the cipher is a keystream: the same
 * function decrypts) */
void CC_STDCALL S4R_RecordEncrypt(void *data, unsigned len)
{
    io::CBlockCipher::DecryptWithKey(kChunkKey, data, (int)len);
}

/* 0x404DA0: the CRC-32 (table at 0xA34120, no inversion) of n bytes, low 16 bits, the two bytes swapped.
 * The record stores this value. */
unsigned CC_STDCALL S4R_RecordChecksum(const uint8_t *p, unsigned n)
{
    uint32_t crc = 0;
    for (unsigned i = 0; i < n; i++)
        crc = (crc >> 8) ^ CRC_TABLE[(crc & 0xff) ^ p[i]];
    uint32_t lo = crc & 0xffff;
    return ((lo & 0xff) << 8) | ((lo >> 8) & 0xff);
}
