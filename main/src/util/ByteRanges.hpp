/* util/ByteRanges.hpp - the byte copy and byte fill helpers of the game's runtime (free functions).
   No class owns them: the vector code of the CEcoSector constructor (0x4975A0) calls them, and they are named after their job. */
#ifndef S4R_BYTERANGES_HPP
#define S4R_BYTERANGES_HPP

#include "msvc6.h"

namespace util {

/* 0x49E800 (stdcall, three stack arguments: first, last, dst; ret 0xC): copies the bytes of [first, last) to dst and returns
   dst advanced by the count. A null dst skips the writes but still advances (as the original). */
uint32_t CopyBytes(uint32_t first, uint32_t last, uint32_t dst);

/* 0x49E830 (stdcall, three stack arguments: dst, count, src; ret 0xC): copies count bytes from src to dst and returns dst + count,
   or 0 when count is 0. A null dst skips the writes but still advances. */
uint32_t FillBytes(uint32_t dst, uint32_t count, uint32_t src);

/* 0x442720 (stdcall, three stack arguments: first, last, dst; ret 0xC): the same as CopyBytes, but in 16-bit steps. first and last
   are the source addresses (last is compared for equality, as the original). Returns dst advanced by the byte count; a null dst
   skips the writes but still advances. */
uint32_t CopyWords(uint32_t first, uint32_t last, uint32_t dst);

/* 0x434940 (cdecl, three stack arguments: first, last, dst; plain ret): copies the words of [first, last) to dst and returns dst
   advanced by the words. Nearly CopyWords, but there is no null check on dst (the writes always happen). An empty range returns dst. */
uint16_t *CopyWordsUnchecked(const uint16_t *first, const uint16_t *last, uint16_t *dst);

/* 0x442750 (stdcall, three stack arguments: dst, count, src; ret 0xC): the word version of FillBytes. Stores the word at src
   count times from dst on (src is not advanced) and returns dst + 2 * count, or 0 when count is 0. A null cursor skips the
   store but still advances (the test is on the cursor, as the original). */
uint32_t FillWords(uint32_t dst, uint32_t count, uint32_t src);

/* 0x4708E0 (cdecl, three stack arguments: first, last, dst; plain ret): copies the 12-byte elements of [first, last) to dst (three
   dwords each, in order) and returns dst advanced by the elements. An empty range returns dst. No null check (the writes always
   happen). Used by the settler list of CManakopter. */
uint32_t CopyTriples(uint32_t first, uint32_t last, uint32_t dst);

}

/* thunks of the functions above (the hook entry points) */
uint32_t CC_STDCALL S4R_ByteCopy(uint32_t first, uint32_t last, uint32_t dst); /* 0x49E800 (ret 0xC) */
uint32_t CC_STDCALL S4R_ByteFill(uint32_t dst, uint32_t count, uint32_t src);  /* 0x49E830 (ret 0xC) */
uint32_t CC_STDCALL S4R_WordCopy(uint32_t first, uint32_t last, uint32_t dst); /* 0x442720 (ret 0xC) */
uint16_t *CC_CDECL S4R_WordCopyUnchecked(uint16_t *first, uint16_t *last, uint16_t *dst); /* 0x434940 (plain ret) */
uint32_t CC_CDECL S4R_CopyTriples(uint32_t first, uint32_t last, uint32_t dst); /* 0x4708E0 (plain ret) */
uint32_t CC_STDCALL S4R_WordFill(uint32_t dst, uint32_t count, uint32_t src);  /* 0x442750 (ret 0xC) */

#endif
