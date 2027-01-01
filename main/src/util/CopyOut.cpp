/**
 * @file CopyOut.cpp
 * @brief util::CopyOut (CopyOut.hpp): copies into an out parameter when it is not null.
 */
#include "msvc6.h"
#include "util/CopyOut.hpp"

namespace util {

/* 0x403770 (cdecl; plain ret): mov eax,[esp+4] (dst); if dst != 0: mov ecx,[esp+8] (src); mov edx,[ecx]; mov [eax],edx */
void *CopyOut::Dword(void *dst, const void *src)
{
    if (dst != nullptr) {
        const uint32_t v = *static_cast<const uint32_t *>(src);
        *static_cast<uint32_t *>(dst) = v;
    }
    return dst;
}

/* 0x49FB70 (cdecl; plain ret): mov eax,[esp+4] (dst); if dst != 0: mov ecx,[esp+8] (src); mov dl,[ecx]; mov [eax],dl */
void *CopyOut::Byte(void *dst, const void *src)
{
    if (dst != nullptr) {
        const uint8_t v = *static_cast<const uint8_t *>(src);
        *static_cast<uint8_t *>(dst) = v;
    }
    return dst;
}

/* 0x4069F0 / 0x406A10 / 0x4096D0 (cdecl; plain ret): if dst != 0: edx = [src]; [dst] = edx; ecx = [src+4]; [dst+4] = ecx */
void *CopyOut::Qword(void *dst, const void *src)
{
    if (dst != nullptr) {
        const uint32_t *s = static_cast<const uint32_t *>(src);
        uint32_t *d = static_cast<uint32_t *>(dst);
        const uint32_t lo = s[0];
        d[0] = lo;
        const uint32_t hi = s[1];
        d[1] = hi;
    }
    return dst;
}

} /* namespace util */

void *CC_CDECL S4R_CopyOut_Dword_403770(void *dst, const void *src)
{
    void *r = util::CopyOut::Dword(dst, src);
    S4R_NO_TAIL_JUMP(); /* keeps the plain ret of this function */
    return r;
}

void *CC_CDECL S4R_CopyOut_Dword_4974E0(void *dst, const void *src)
{
    void *r = util::CopyOut::Dword(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_CDECL S4R_CopyOut_Byte_49FB70(void *dst, const void *src)
{
    void *r = util::CopyOut::Byte(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_CDECL S4R_CopyOut_Qword_4069F0(void *dst, const void *src)
{
    void *r = util::CopyOut::Qword(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_CDECL S4R_CopyOut_Qword_406A10(void *dst, const void *src)
{
    void *r = util::CopyOut::Qword(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_CDECL S4R_CopyOut_Qword_4096D0(void *dst, const void *src)
{
    void *r = util::CopyOut::Qword(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}
