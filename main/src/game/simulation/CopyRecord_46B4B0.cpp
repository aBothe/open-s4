/*
 * CopyRecord_46B4B0.cpp - 0x46B4B0 (thiscall: the destination in ecx, the source as the one stack argument; ret 4).
 * The name and the owner are guesses. The listing copies, field by field, the bytes 4 to 0x15 (6 bytes, five words, then two
 * bytes; 0x12 bytes in all); bytes 0 to 3 are not touched. eax is the destination at the end.
 */
#include "game/simulation/CopyRecord_46B4B0.hpp"

namespace {

constexpr uint32_t RECORD_FIRST_COPIED = 4;  /* the first byte of the copied range */
constexpr uint32_t RECORD_END = 0x16;        /* one past the last copied byte */

}

/* 0x46B4B0 (thiscall, one stack argument: the source; ret 4) */
void *CC_THISCALL S4R_CopyRecord_46B4B0(void *dst, const void *src)
{
    auto *d = static_cast<uint8_t *>(dst);
    const auto *s = static_cast<const uint8_t *>(src);
    for (uint32_t i = RECORD_FIRST_COPIED; i < RECORD_END; ++i)
        d[i] = s[i];
    return dst;
}
