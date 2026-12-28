/*
 * EcoCopyDwordRange.cpp - copies the dwords of [begin, end) to out, in order (0x198051D0, EconomyAI.dll). Names are guesses.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoCopyDwordRange.hpp"

namespace engine::economyai {

/* 0x198051D0 (cdecl, three stack arguments: begin, end, out; plain ret; returns the out pointer after the last copied dword).
 * The loop runs only while begin differs from end; with an empty range the result is out. */
int32_t *EcoCopyDwordRange(const int32_t *begin, const int32_t *end, int32_t *out)
{
    while (begin != end) {
        *out = *begin;
        ++begin;
        ++out;
    }
    return out;
}

/* ---- thunk: original calling convention (cdecl, plain ret); eax holds the result ---- */

int32_t *CC_CDECL S4R_EcoCopyDwordRange(const int32_t *begin, const int32_t *end, int32_t *out)
{
    int32_t *result = EcoCopyDwordRange(begin, end, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
