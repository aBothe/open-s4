/**
 * @file ByteRanges.cpp
 * @brief util::CopyBytes, util::FillBytes and util::CopyWords (ByteRanges.hpp)
 * @details
 *   0x49E800 (stdcall, ret 0xC) and 0x49E830 (stdcall, ret 0xC): byte copy and byte copy/fill, verified in the disassembly.
 *   0x442720 (stdcall, ret 0xC): word copy, verified in the disassembly.
 *   Both are free functions (no class owns them); see ByteRanges.hpp.
 */

/* util/ByteRanges.cpp - see ByteRanges.hpp. */
#include "msvc6.h"
#include "util/ByteRanges.hpp"

namespace util {

uint32_t CopyBytes(uint32_t first, uint32_t last, uint32_t dst)
{
    /* 0x49E800: the loop stops at last (equality, as the original); the destination pointer advances even when it is null */
    uint32_t out = dst;
    for (uint32_t src = first; src != last; ++src) {
        if (out != 0)
            *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(out)) = *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(src));
        ++out;
    }
    return out;
}

uint32_t CopyWords(uint32_t first, uint32_t last, uint32_t dst)
{
    /* 0x442720: 16-bit steps; the loop stops at last (equality), an empty range returns dst unchanged */
    uint32_t out = dst;
    for (uint32_t src = first; src != last; src += 2) {
        if (out != 0)
            *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(out)) = *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(src));
        out += 2;
    }
    return out;
}

uint16_t *CopyWordsUnchecked(const uint16_t *first, const uint16_t *last, uint16_t *dst)
{
    /* 0x434940: the loop stops at last (equality); the writes are not checked for null (as the original); an empty range gives dst */
    uint16_t *out = dst;
    for (const uint16_t *src = first; src != last; ++src, ++out)
        *out = *src;
    return out;
}

uint32_t FillBytes(uint32_t dst, uint32_t count, uint32_t src)
{
    /* 0x49E830: count 0 returns 0 (the original returns the count register); otherwise the result is dst + count */
    if (count == 0)
        return 0;
    uint32_t out = dst;
    for (uint32_t i = count; i != 0; --i) {
        if (out != 0)
            *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(out)) = *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(src));
        ++out;
    }
    return out;
}

uint32_t FillWords(uint32_t dst, uint32_t count, uint32_t src)
{
    /* 0x442750: the word of src is stored count times (src is not advanced); count 0 returns 0 (the count register, as the
       original); otherwise the cursor advances 2 per word and the result is dst + 2 * count. The null test is on the cursor. */
    if (count == 0)
        return 0;
    uint32_t out = dst;
    for (uint32_t i = count; i != 0; --i) {
        if (out != 0) /* the word is read here each time, as the original (the source is read only for a non-null cursor) */
            *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(out)) = *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(src));
        out += 2;
    }
    return out;
}

}

uint32_t CC_STDCALL S4R_ByteCopy(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t r = util::CopyBytes(first, last, dst);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here (no tail jump to the namespace function) */
    return r;
}

uint32_t CC_STDCALL S4R_WordCopy(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t r = util::CopyWords(first, last, dst);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here (no tail jump to the namespace function) */
    return r;
}

uint16_t *CC_CDECL S4R_WordCopyUnchecked(uint16_t *first, uint16_t *last, uint16_t *dst)
{
    uint16_t *const r = util::CopyWordsUnchecked(first, last, dst);
    S4R_NO_TAIL_JUMP();   /* keeps the plain ret here (no tail jump to the namespace function) */
    return r;
}

uint32_t CC_STDCALL S4R_ByteFill(uint32_t dst, uint32_t count, uint32_t src)
{
    uint32_t r = util::FillBytes(dst, count, src);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here (no tail jump to the namespace function) */
    return r;
}

uint32_t CC_STDCALL S4R_WordFill(uint32_t dst, uint32_t count, uint32_t src)
{
    uint32_t r = util::FillWords(dst, count, src);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here (no tail jump to the namespace function) */
    return r;
}

/* 0x4708E0 (cdecl, three stack arguments; plain ret): see ByteRanges.hpp. The three dwords of each element are read and written
   in the original's order (read the first, write it, and so on), so an overlap of the ranges copies the same way. */
uint32_t util::CopyTriples(uint32_t first, uint32_t last, uint32_t dst)
{
    if (first == last)
        return dst;
    uint32_t src = first;
    uint32_t out = dst;
    do {
        const uint32_t *s = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(src));
        uint32_t *d = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(out));
        const uint32_t a = s[0];
        d[0] = a;
        const uint32_t b = s[1];
        d[1] = b;
        const uint32_t c = s[2];
        d[2] = c;
        src += 12u;
        out += 12u;
    } while (src != last);
    return out;
}

uint32_t CC_CDECL S4R_CopyTriples(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t r = util::CopyTriples(first, last, dst);
    S4R_NO_TAIL_JUMP();   /* keeps the plain ret here (no tail jump to the namespace function) */
    return r;
}
