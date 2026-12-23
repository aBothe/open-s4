/* game/ecosector/EcoRecordCopy.hpp - the copy and fill helpers of the eco sector's 8-byte pairs and 12-byte records (free of any
   vector: they take the addresses they work on). Used by CEcoSector_PairInsert.cpp through the original's addresses. */
#ifndef S4R_GAME_ECOSECTOR_ECORECORDCOPY_HPP
#define S4R_GAME_ECOSECTOR_ECORECORDCOPY_HPP

#include "msvc6.h"

namespace game::ecosector {

struct EcoRecordCopy {
    /* 0x49E8D0 and 0x49E9D0 (stdcall, three stack arguments: first, last, dst; ret 0xC): copies the 8-byte pairs of [first, last)
       to dst, advancing both by 8 per pair. A null dst skips the writes but still advances. Returns dst advanced by the count
       (dst itself when first equals last). */
    static uint32_t CopyPairRange(uint32_t first, uint32_t last, uint32_t dst);

    /* 0x49E910 and 0x49EA10 (stdcall, three stack arguments: dst, count, src; ret 0xC): fills count copies of the pair at src
       from dst on (src is not advanced). Returns dst advanced by 8 * count, or 0 when count is 0. */
    static uint32_t FillPairs(uint32_t dst, uint32_t count, uint32_t src);

    /* 0x49E940 (stdcall, three stack arguments: first, last, dst; ret 0xC): copies the 12-byte records of [first, last) to dst,
       advancing both by 12 per record. A null dst skips the writes. Returns dst advanced by the count (dst when first equals last). */
    static uint32_t CopyTripleRange(uint32_t first, uint32_t last, uint32_t dst);

    /* 0x49E990 (stdcall, three stack arguments: dst, count, src; ret 0xC): fills count copies of the 12-byte record at src from dst
       on (src is not advanced). Returns dst advanced by 12 * count, or 0 when count is 0. */
    static uint32_t FillTriples(uint32_t dst, uint32_t count, uint32_t src);

    /* 0x49FC30 and 0x49FC70 (cdecl, two stack arguments: dst, src; plain ret): copies the 8-byte pair at src to dst when dst is not
       null. Returns dst (the original leaves it in eax). */
    static uint32_t CopyPair(uint32_t dst, uint32_t src);

    /* 0x49FC50 (cdecl, two stack arguments: dst, src; plain ret): copies the 12-byte record at src to dst when dst is not null.
       Returns dst (the original leaves it in eax). */
    static uint32_t CopyTriple(uint32_t dst, uint32_t src);
};

} /* namespace game::ecosector */

uint32_t CC_STDCALL S4R_EcoRecordCopy_CopyPairRange(uint32_t first, uint32_t last, uint32_t dst); /* 0x49E8D0, 0x49E9D0 (ret 0xC) */
uint32_t CC_STDCALL S4R_EcoRecordCopy_FillPairs(uint32_t dst, uint32_t count, uint32_t src);      /* 0x49E910, 0x49EA10 (ret 0xC) */
uint32_t CC_STDCALL S4R_EcoRecordCopy_CopyTripleRange(uint32_t first, uint32_t last, uint32_t dst); /* 0x49E940 (ret 0xC) */
uint32_t CC_STDCALL S4R_EcoRecordCopy_FillTriples(uint32_t dst, uint32_t count, uint32_t src);     /* 0x49E990 (ret 0xC) */
uint32_t CC_CDECL S4R_EcoRecordCopy_CopyPair(uint32_t dst, uint32_t src);                           /* 0x49FC30, 0x49FC70 (ret 0) */
uint32_t CC_CDECL S4R_EcoRecordCopy_CopyTriple(uint32_t dst, uint32_t src);                         /* 0x49FC50 (ret 0) */

#endif
