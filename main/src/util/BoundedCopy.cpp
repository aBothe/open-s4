/* util/BoundedCopy.cpp - the bounded copies 0x4F0D10 (bytes) and 0x4F0D60 (16-bit units). */
#include "util/BoundedCopy.hpp"

namespace util {

/* 0x4F0D10 (cdecl; ret): if (dst != 0 && n != 0) copy src to dst while the unit is not zero and fewer than n-1 units
 * have been copied, then write the terminating zero. The destination is returned in every case. */
char *BoundedCopy::Chars(char *dst, const char *src, uint32_t n)
{
    if (dst != nullptr && n != 0) {
        const uint32_t limit = n - 1;
        uint32_t i = 0;
        while (i < limit && src[i] != 0) {
            dst[i] = src[i];
            ++i;
        }
        dst[i] = 0;
    }
    return dst;
}

/* 0x4F0D60 (cdecl; ret): the same copy in 16-bit units; the count n is in units too. */
uint16_t *BoundedCopy::Words(uint16_t *dst, const uint16_t *src, uint32_t n)
{
    if (dst != nullptr && n != 0) {
        const uint32_t limit = n - 1;
        uint32_t i = 0;
        while (i < limit && src[i] != 0) {
            dst[i] = src[i];
            ++i;
        }
        dst[i] = 0;
    }
    return dst;
}

} /* namespace util */

char *CC_CDECL S4R_BoundedCopy_Chars(char *dst, const char *src, uint32_t n)
{
    char *r = util::BoundedCopy::Chars(dst, src, n);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint16_t *CC_CDECL S4R_BoundedCopy_Words(uint16_t *dst, const uint16_t *src, uint32_t n)
{
    uint16_t *r = util::BoundedCopy::Words(dst, src, n);
    S4R_NO_TAIL_JUMP();
    return r;
}
