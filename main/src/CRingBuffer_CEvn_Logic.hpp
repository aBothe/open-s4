/* CRingBuffer_CEvn_Logic.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The instance of the ring-buffer template for CEvn_Logic (RTTI name ?$CRingBuffer@VCEvn_Logic@@, vtable 0x5DC41C). Only
 * what its deleting destructor (0x4E73B0) uses is declared: the pointer at +0x14, which the destructor releases through slot 2
 * of its vtable with flag 3 before it frees the object. The rest of the layout is not known yet; the name is a placeholder
 * until the template is identified.
 */
#ifndef S4R_CRINGBUFFER_CEVNLOGIC_HPP
#define S4R_CRINGBUFFER_CEVNLOGIC_HPP

#include "msvc6.h"

class CRingBuffer_CEvn_Logic {
public:
    /* 0x4E73B0 (vtable slot 0 of 0x5DC41C; thiscall, one stack argument; ret 4): stores the vtable, releases the pointer at
     * +0x14 through slot 2 of its vtable with flag 3 (when set), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* +0x14: the object the ring buffer owns (released by the destructor) */
    uint8_t pad00[0x14];
    void   *owned14;
};

void *CC_THISCALL S4R_CRingBuffer_CEvn_Logic_DeletingDestructor(CRingBuffer_CEvn_Logic *self, uint8_t flags); /* 0x4E73B0 */

#endif
