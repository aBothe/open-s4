/**
 * @file Adler32.cpp
 * @brief util::Adler32 (Adler32.hpp): the zlib Adler-32 of the runtime
 * @details
 *   `Adler32` (0x58A740, stdcall, ret 0xC). The sync checksum of the logic (`CMapObjectMgr::LogicCrc`, 0x62C980) and the
 *   "!hjb" file check use it. The logic tick itself is in `CMapObjectMgr_LogicUpdate.cpp`.
 *   Checked: checkrets 0 mismatches.
 */

/* util/Adler32.cpp - see Adler32.hpp. */
#include "msvc6.h"
#include "util/Adler32.hpp"

namespace util {

#define ADLER_MOD  65521u   /* the largest prime below 65536 */
#define ADLER_NMAX 0x15B0u  /* the most bytes that cannot overflow the sums before the reduction */

uint32_t Adler32(const void *bytes, uint32_t length, uint32_t adler)
{
    if (bytes == nullptr)
        return adler;
    const uint8_t *p = static_cast<const uint8_t *>(bytes);
    uint32_t s1 = adler & 0xFFFF;
    uint32_t s2 = adler >> 16;
    while (length > 0) {
        uint32_t n = length < ADLER_NMAX ? length : ADLER_NMAX;
        length -= n;
        while (n-- > 0) {
            s1 += *p++;
            s2 += s1;
        }
        s1 %= ADLER_MOD;
        s2 %= ADLER_MOD;
    }
    return (s2 << 16) | s1;
}

}

uint32_t CC_STDCALL S4R_Adler32(const void *bytes, uint32_t length, uint32_t adler)
{
    return util::Adler32(bytes, length, adler);
}
