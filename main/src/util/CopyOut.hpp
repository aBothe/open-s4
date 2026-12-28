/* util/CopyOut.hpp - small copies into an out parameter. The class name is a guess (the game has no name for these). */
#ifndef S4R_UTIL_COPYOUT_HPP
#define S4R_UTIL_COPYOUT_HPP

#include "msvc6.h"

namespace util {

class CopyOut {
public:
    /* 0x403770 and 0x4974E0 (cdecl, two stack arguments: dst, src; plain ret): if dst is not null, copies one dword from *src
     * to *dst. Returns dst in every case (eax is not changed). The two originals are identical. */
    static void *Dword(void *dst, const void *src);
    /* 0x49FB70 (cdecl, two stack arguments: dst, src; plain ret): if dst is not null, copies one byte from *src to *dst.
     * Returns dst in every case. */
    static void *Byte(void *dst, const void *src);
    /* 0x4069F0, 0x406A10 and 0x4096D0 (cdecl, two stack arguments: dst, src; plain ret): if dst is not null, copies the
     * two dwords at src to dst. Returns dst in every case. The three originals are identical. */
    static void *Qword(void *dst, const void *src);
};

} /* namespace util */

/* hook entries (cdecl, plain ret; each returns dst in eax) */
void *CC_CDECL S4R_CopyOut_Dword_403770(void *dst, const void *src); /* 0x403770 */
void *CC_CDECL S4R_CopyOut_Dword_4974E0(void *dst, const void *src); /* 0x4974E0 */
void *CC_CDECL S4R_CopyOut_Byte_49FB70(void *dst, const void *src); /* 0x49FB70 */
void *CC_CDECL S4R_CopyOut_Qword_4069F0(void *dst, const void *src); /* 0x4069F0 */
void *CC_CDECL S4R_CopyOut_Qword_406A10(void *dst, const void *src); /* 0x406A10 */
void *CC_CDECL S4R_CopyOut_Qword_4096D0(void *dst, const void *src); /* 0x4096D0 */

#endif
