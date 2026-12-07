/*
 * PackedEncoderTest.cpp - test switch (not part of the original): S4REBUILD_ENCTEST=1 compares the packed compressor
 * of the original (0x404BE0, whose hook is left out with S4REBUILD_SKIP=chunk pack) with the rebuilt one
 * (S4R_PackedCompress, the C++ encoder) on a corpus of inputs, at the start of the game. The result goes to the log.
 * Compiled only with "build.cmd test" (S4R_TESTS).
 */
#ifdef S4R_TESTS

#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/PackedEncoder.hpp"

namespace {

typedef unsigned (CC_CDECL *CompressProc)(uint8_t *out, const uint8_t *in, unsigned n);
#define ORIG_PACKED_COMPRESS ((CompressProc)0x00404BE0)

struct Rng {
    uint32_t s;
    uint32_t Next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
};

enum Kind { kZeros, kRandom, kText, kRuns, kPeriod7, kKinds };

const char *KindName(int kind)
{
    static const char *const names[kKinds] = { "zeros", "random", "text", "runs", "period7" };
    return names[kind];
}

void Fill(uint8_t *p, unsigned n, int kind, Rng &r)
{
    for (unsigned i = 0; i < n; i++) {
        switch (kind) {
        case kZeros:
            p[i] = 0;
            break;
        case kRandom:
            p[i] = (uint8_t)r.Next();
            break;
        case kText:
            p[i] = (uint8_t)('a' + (r.Next() % 4));
            break;
        case kRuns:
            /* runs of a byte value of 1 to 40 bytes, values from a small set */
            if (i == 0 || (r.Next() % 40) == 0)
                p[i] = (uint8_t)(r.Next() % 7);
            else
                p[i] = p[i - 1];
            break;
        default:
            p[i] = (uint8_t)((i % 7) * 31 + (r.Next() % 3 == 0 ? 1 : 0));
            break;
        }
    }
}

} /* namespace */

void S4R_PackedEncoderSelfTest()
{
    static const unsigned sizes[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 255, 256, 257,
        1000, 4095, 4096, 4097, 8000, 65535, 65536, 65537, 70000, 131072, 200000,
    };
    const unsigned bigSizes[] = { 4000000, 4000001 };
    const unsigned nSmall = sizeof(sizes) / sizeof(sizes[0]);

    Rng rng = { 0x2545F491u };
    unsigned cases = 0;
    unsigned bad = 0;

    for (unsigned si = 0; si < nSmall + 2; si++) {
        unsigned n = si < nSmall ? sizes[si] : bigSizes[si - nSmall];
        for (int kind = 0; kind < kKinds; kind++) {
            if (n > 70000 && kind > kText)
                continue;
            uint8_t *in = (uint8_t *)game_new(n + 1);
            Fill(in, n, kind, rng);
            unsigned cap = n + n / 2 + 0x40;
            uint8_t *o1 = (uint8_t *)game_new(cap);
            uint8_t *o2 = (uint8_t *)game_new(cap);
            unsigned n1 = ORIG_PACKED_COMPRESS(o1, in, n);
            unsigned n2 = S4R_PackedCompress(o2, in, n);
            cases++;
            unsigned firstDiff = 0xFFFFFFFFu;
            if (n1 == n2) {
                for (unsigned i = 0; i < n1; i++) {
                    if (o1[i] != o2[i]) {
                        firstDiff = i;
                        break;
                    }
                }
            }
            if (n1 != n2 || firstDiff != 0xFFFFFFFFu) {
                bad++;
                S4R_Log("packed test MISMATCH: n=%u kind=%s original=%u rebuilt=%u first diff at %u",
                        n, KindName(kind), n1, n2, firstDiff);
            } else {
                S4R_Log("packed test ok: n=%u kind=%s packed=%u", n, KindName(kind), n1);
            }
            game_delete(o2);
            game_delete(o1);
            game_delete(in);
        }
    }
    S4R_Log("packed test done: %u cases, %u mismatches", cases, bad);
}

#endif /* S4R_TESTS */
