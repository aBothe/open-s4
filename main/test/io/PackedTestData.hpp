/**
 * @file PackedTestData.hpp
 * @brief test (not part of the game)
 * @details
 *   the test inputs of the packed tests: zeros, random, a small alphabet, runs and a period.
 */

/* PackedTestData.hpp - the test inputs of the packed format's tests (main/test/io): a small generator with the kinds of
 * data the records have (zeros, random bytes, a small alphabet, runs, a period). Test code only (S4R_TESTS). */
#ifndef S4R_TEST_PACKEDTESTDATA_HPP
#define S4R_TEST_PACKEDTESTDATA_HPP

#include "msvc6.h"

namespace test {

struct PackedRng {
    uint32_t s;
    uint32_t Next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
};

enum PackedKind { kZeros, kRandom, kText, kRuns, kPeriod7, kKinds };

inline const char *PackedKindName(int kind)
{
    static const char *const names[kKinds] = { "zeros", "random", "text", "runs", "period7" };
    return names[kind];
}

inline void PackedFill(uint8_t *p, unsigned n, int kind, PackedRng &r)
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

}

#endif
