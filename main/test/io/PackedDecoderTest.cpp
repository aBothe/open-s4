/**
 * @file PackedDecoderTest.cpp
 * @brief test (not part of the game)
 * @details
 *   the decoder test against the original driver 0x59DD00 and wrapper 0x589250 (`S4REBUILD_DECTEST=1`, `S4REBUILD_SKIP=packed decode driver,packed decode core,packed decoder new,packed decoder delete`): compiled only by `build.cmd test`.
 */

/*
 * PackedDecoderTest.cpp - test switch (not part of the original): S4REBUILD_DECTEST=1 compares the packed decoder of the
 * original with the rebuilt one, at the start of the game (main/test, S4R_TESTS):
 *  - the driver (0x59DD00, the archive key or not) on packed records of the rebuilt encoder: round trips;
 *  - the same on corrupted and truncated records and wrong sizes: the same result and the same bytes, failing where
 *    the original fails;
 *  - the wrapper (0x589250) with its out-parameters (the remainders), looping over the blocks of a big record as the
 *    chunk reader does.
 * The original's hooks are left out with S4REBUILD_SKIP=packed decode driver,packed decode core,packed decoder new,
 * packed decoder delete. The results go to the log.
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/Log.hpp"
#include "io/CMapFile.hpp"
#include "io/Cipher.hpp"
#include "io/PackedEncoder.hpp"
#include "io/PackedDecoder.hpp"
#include "PackedTestData.hpp"

namespace {

typedef unsigned (CC_STDCALL *DriverProc)(uint8_t *dst, unsigned size, const uint8_t *src, unsigned srcLen, unsigned archive);
#define ORIG_DECODE_DRIVER ((DriverProc)0x0059DD00)
typedef void *(CC_CDECL *NewProc)(void);
#define ORIG_DECODER_NEW ((NewProc)0x00589230)
typedef void (CC_CDECL *DeleteProc)(void *self);
#define ORIG_DECODER_DELETE ((DeleteProc)0x00589270)
typedef int (CC_CDECL *CoreProc)(void *self, uint8_t *dst, int *outLen, const uint8_t *in, int *inLen);
#define ORIG_DECODER_CORE ((CoreProc)0x00589250)

const unsigned kFill = 0xCD;

/* counts the difference of two result sets; logs one line per mismatch */
void Report(const char *what, unsigned n, int kind, unsigned &cases, unsigned &bad, bool same, const char *detail)
{
    cases++;
    if (!same) {
        bad++;
        S4R_Log("packed decode MISMATCH: %s n=%u kind=%s %s", what, n, test::PackedKindName(kind), detail);
    } else {
        S4R_Log("packed decode ok: %s n=%u kind=%s", what, n, test::PackedKindName(kind));
    }
}

bool SameBytes(const uint8_t *a, const uint8_t *b, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        if (a[i] != b[i])
            return false;
    }
    return true;
}

/* the core through the wrapper (0x589250) on a fresh object of each side. The windows are filled with a pattern first:
 * a damaged record can point before the data, and the window bytes there are the heap's (not defined) in both. */
bool CoreCase(const uint8_t *packed, unsigned np, unsigned size, int &origRes, int &newRes)
{
    unsigned cap = size + 0x40;
    uint8_t *o1 = (uint8_t *)game_new(cap);
    uint8_t *o2 = (uint8_t *)game_new(cap);
    uint8_t *c1 = (uint8_t *)game_new(np + 1);
    uint8_t *c2 = (uint8_t *)game_new(np + 1);
    for (unsigned i = 0; i < np; i++) {
        c1[i] = packed[i];
        c2[i] = packed[i];
    }
    for (unsigned i = 0; i < cap; i++) {
        o1[i] = kFill;
        o2[i] = kFill;
    }
    void *obj1 = ORIG_DECODER_NEW();
    io::PackedDecoder *obj2 = io::PackedDecoder::New();
    uint8_t *w1 = *(uint8_t **)obj1;
    for (unsigned i = 0; i < 0x10000; i++) {
        w1[i] = 0xA5;
        obj2->window[i] = 0xA5;
    }
    int outLen1 = (int)size, inLen1 = (int)np;
    int outLen2 = (int)size, inLen2 = (int)np;
    origRes = ORIG_DECODER_CORE(obj1, o1, &outLen1, c1, &inLen1);
    newRes = S4R_PackedDecoder_Core(obj2, o2, &outLen2, c2, &inLen2);
    ORIG_DECODER_DELETE(obj1);
    io::PackedDecoder::Delete(obj2);
    bool same = origRes == newRes && outLen1 == outLen2 && inLen1 == inLen2 && SameBytes(o1, o2, cap);
    game_delete(c2);
    game_delete(c1);
    game_delete(o2);
    game_delete(o1);
    return same;
}

} /* namespace */

/* the driver on one record: the original and the rebuilt, the same bytes and the same result; the record may be
 * damaged (the caller's copy). Returns whether they agree. */
static bool DriverCase(const uint8_t *packed, unsigned np, unsigned size, unsigned archive, uint8_t *expect,
                       unsigned &origRes, unsigned &newRes)
{
    unsigned cap = size + 0x40;
    uint8_t *o1 = (uint8_t *)game_new(cap);
    uint8_t *o2 = (uint8_t *)game_new(cap);
    uint8_t *c1 = (uint8_t *)game_new(np + 1);
    uint8_t *c2 = (uint8_t *)game_new(np + 1);
    for (unsigned i = 0; i < np; i++) {
        c1[i] = packed[i];
        c2[i] = packed[i];
    }
    for (unsigned i = 0; i < cap; i++) {
        o1[i] = kFill;
        o2[i] = kFill;
    }
    origRes = ORIG_DECODE_DRIVER(o1, size, c1, np, archive);
    newRes = S4R_PackedDecodeDriver(o2, size, c2, np, archive);
    bool same = origRes == newRes && SameBytes(o1, o2, cap);
    if (expect && origRes == size)
        same = same && SameBytes(o1, expect, size);
    game_delete(c2);
    game_delete(c1);
    game_delete(o2);
    game_delete(o1);
    return same;
}

void S4R_PackedDecoderSelfTest()
{
    static const unsigned sizes[] = {
        1, 2, 3, 4, 5, 6, 9, 16, 17, 33, 64, 65, 255, 256, 257, 1000, 4096, 4097, 8000, 65536, 65537, 70000, 131072,
    };
    const unsigned nSizes = sizeof(sizes) / sizeof(sizes[0]);
    test::PackedRng rng = { 0x7A3C5E11u };
    unsigned cases = 0;
    unsigned bad = 0;

    /* 1. round trips, plain and with the archive's key */
    for (unsigned si = 0; si < nSizes; si++) {
        unsigned n = sizes[si];
        for (int kind = 0; kind < test::kKinds; kind++) {
            uint8_t *in = (uint8_t *)game_new(n);
            test::PackedFill(in, n, kind, rng);
            uint8_t *packed = (uint8_t *)game_new(n + n / 2 + 0x40);
            unsigned np = S4R_PackedCompress(packed, in, n);

            unsigned o = 0, w = 0;
            bool same = DriverCase(packed, np, n, 0, in, o, w);
            Report("driver", n, kind, cases, bad, same && o == n && w == n, "plain record");

            /* the archive's record: the key is applied to the packed bytes (the same keystream both ways) */
            uint8_t *enc = (uint8_t *)game_new(np + 1);
            for (unsigned i = 0; i < np; i++)
                enc[i] = packed[i];
            io::CBlockCipher::DecryptWithKey("01234567890123456789", enc, (int)np);
            o = w = 0;
            same = DriverCase(enc, np, n, 1, in, o, w);
            Report("driver archive", n, kind, cases, bad, same && o == n && w == n, "encrypted record");
            game_delete(enc);

            game_delete(packed);
            game_delete(in);
        }
    }

    /* 2. damaged and truncated records, wrong sizes: the same failure and the same partial output */
    for (unsigned si = 3; si < nSizes; si += 2) {
        unsigned n = sizes[si];
        uint8_t *in = (uint8_t *)game_new(n);
        test::PackedFill(in, n, test::kText, rng);
        uint8_t *packed = (uint8_t *)game_new(n + n / 2 + 0x40);
        unsigned np = S4R_PackedCompress(packed, in, n);
        for (int trial = 0; trial < 6; trial++) {
            uint8_t *bad2 = (uint8_t *)game_new(np + 1);
            for (unsigned i = 0; i < np; i++)
                bad2[i] = packed[i];
            unsigned len = np;
            unsigned size = n;
            if (trial < 3) {
                /* flip a byte at a random place */
                unsigned at = rng.Next() % np;
                bad2[at] ^= (uint8_t)(1 + rng.Next() % 255);
            } else if (trial == 3) {
                len = np / 2;      /* truncated */
            } else if (trial == 4) {
                size = n - n / 3;  /* room shorter than the data */
            } else {
                size = n + 7;      /* more room than the data */
            }
            int r1 = 0, r2 = 0;
            bool same = CoreCase(bad2, len, size, r1, r2);
            if (!same)
                S4R_Log("packed decode damaged trial %d: original %d, rebuilt %d", trial, r1, r2);
            Report("core damaged", n, test::kText, cases, bad, same, "");
            game_delete(bad2);
        }
        game_delete(packed);
        game_delete(in);
    }

    /* 3. the wrapper with its out-parameters, the blocks of a big record in a loop (the chunk reader's loop) */
    const unsigned bigSizes[] = { 1000, 4000001 };
    for (unsigned bi = 0; bi < 2; bi++) {
        unsigned n = bigSizes[bi];
        uint8_t *in = (uint8_t *)game_new(n);
        test::PackedFill(in, n, bi == 0 ? test::kRandom : test::kText, rng);
        uint8_t *packed = (uint8_t *)game_new(n + n / 2 + 0x40);
        unsigned np = S4R_PackedCompress(packed, in, n);

        uint8_t *o1 = (uint8_t *)game_new(n + 0x40);
        uint8_t *o2 = (uint8_t *)game_new(n + 0x40);
        for (unsigned i = 0; i < n + 0x40; i++) {
            o1[i] = kFill;
            o2[i] = kFill;
        }
        void *obj1 = ORIG_DECODER_NEW();
        io::PackedDecoder *obj2 = io::PackedDecoder::New();
        uint8_t *d1 = o1, *d2 = o2;
        const uint8_t *p1 = packed, *p2 = packed;
        int remOut1 = (int)n, remOut2 = (int)n, remIn1 = (int)np, remIn2 = (int)np;
        int res1 = 1, res2 = 1;
        int loops = 0;
        while (remOut1 > 0 && res1) {
            int outLen1 = remOut1, inLen1 = remIn1;
            res1 = ORIG_DECODER_CORE(obj1, d1, &outLen1, p1, &inLen1);
            if (!res1)
                break;
            d1 += remOut1 - outLen1;
            p1 += remIn1 - inLen1;
            remOut1 = outLen1;
            remIn1 = inLen1;
            loops++;
        }
        for (int l2 = 0; remOut2 > 0 && res2 && l2 < 100000; l2++) {
            int outLen2 = remOut2, inLen2 = remIn2;
            res2 = S4R_PackedDecoder_Core(obj2, d2, &outLen2, p2, &inLen2);
            if (!res2)
                break;
            d2 += remOut2 - outLen2;
            p2 += remIn2 - inLen2;
            remOut2 = outLen2;
            remIn2 = inLen2;
        }
        ORIG_DECODER_DELETE(obj1);
        io::PackedDecoder::Delete(obj2);

        bool same = res1 == res2 && remOut1 == remOut2 && remIn1 == remIn2 && SameBytes(o1, o2, n + 0x40);
        S4R_Log("packed decode wrapper loop: %d blocks, left over original %d/%d, rebuilt %d/%d", loops, remOut1,
                remIn1, remOut2, remIn2);
        Report("wrapper loop", n, bi == 0 ? test::kRandom : test::kText, cases, bad, same && remOut1 == 0, "");

        game_delete(o2);
        game_delete(o1);
        game_delete(packed);
        game_delete(in);
    }

    S4R_Log("packed decode done: %u cases, %u mismatches", cases, bad);
}

#endif /* S4R_TESTS */
