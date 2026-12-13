/**
 * @file PackedSort.cpp
 * @brief io (free functions of the packed format)
 * @details
 *   the symbol counts shared by the encoder and the decoder: the pairs (index, count) sorted by count (0x5A00D0 with the shell sort 0x5A0010), the counts halved in the table. Checked with the encoder and decoder tests.
 */

/*
 * PackedSort.cpp - the symbol counts of the packed format, shared by the encoder (io/PackedEncoder.cpp) and the decoder
 * (io/PackedDecoder.cpp): the pairs (index, count) of the 274 symbols, sorted by count (0x5A00D0, with the shell sort
 * 0x5A0010). Both the encoder's header and the decoder's table rebuild take the counts this way; the counts are halved
 * in the table after the pairs are taken.
 */
#include "s4.h"
#include "io/PackedDecoder.hpp"
#include "io/PackedEncoder.hpp"

using io::PackedDecoder;
using io::PackedEncoder;

namespace io {

namespace {

/* 0x5A0010: the shell sort of the dwords a[1..n] (1-based: the low word of an element is the index, the high word the
 * count; both compared as signed words, the count first) */
void ShellSort(uint32_t *a, int n)
{
    int i = 0x28, gap = 0x28;
    for (;;) {
        i++;
        while (n < i) {
            gap = gap / 3;
            i = gap;
            if (gap < 1)
                return;
            i++;
        }
        uint32_t key = a[i];
        int idx = i;
        if (gap < idx) {
            int16_t keyHi = (int16_t)(key >> 16);
            int16_t keyLo = (int16_t)key;
            do {
                uint32_t v = a[idx - gap];
                int d = (int)(int16_t)(v >> 16) - (int)keyHi;
                if (d == 0)
                    d = (int)(int16_t)v - (int)keyLo;
                if (d >= 0)
                    break;
                a[idx] = a[idx - gap];
                idx -= gap;
            } while (gap < idx);
        }
        a[idx] = key;
    }
}

} /* namespace */

/* 0x5A00D0: the pairs (index, count) of the 274 symbols into pairs (548 words), the counts halved in the table, the
 * pairs sorted by count; returns the sum of the counts (before halving). The caller's counts are the table's */
int PackedCountsSort(uint16_t *counts, uint16_t *pairs)
{
    int sum = 0;
    for (int i = 0; i < 0x112; i++) {
        int16_t cnt = (int16_t)counts[i];
        pairs[2 * i]     = (uint16_t)i;
        pairs[2 * i + 1] = (uint16_t)cnt;
        sum += cnt;
        counts[i] = (uint16_t)(int16_t)(cnt >> 1);
    }
    /* the sort works on the pairs as dwords, one based: element i is pair i-1 */
    ShellSort((uint32_t *)((uint8_t *)pairs - 4), 0x112);
    return sum;
}

} /* namespace io */
