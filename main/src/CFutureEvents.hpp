/* CFutureEvents.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The future-events list of the game (RTTI name .?AVCFutureEvents@@, vtable 0x5D71A0). Its scalar deleting destructor is
 * 0x4A48A0. The destructor body (0x4A48D0) stores the vtable 0x5D6FE0 at the object. The object is entered at +4 of its
 * allocation: the destructor frees the block at this-4 when bit 0 of the flags is set, and returns that block address.
 */
#ifndef S4R_CFUTUREEVENTS_HPP
#define S4R_CFUTUREEVENTS_HPP

#include "msvc6.h"

class CFutureEvents {
public:
    /* 0x4A48D0 (thiscall, no stack argument): stores the vtable 0x5D6FE0 at this. */
    void DtorBody();

    /* 0x4A48A0 (vtable slot 0 of 0x5D71A0; thiscall, one stack argument; ret 4): runs DtorBody, frees the block at this-4
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns the block address (this-4) on both paths. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x4A4950 (thiscall, two stack arguments, ret 8; the name is a guess): links the record `node` after the record `after` in
     * the list of 24-byte records at this + 0x10 (index * 24). Uses the low words: the node's prev word (+0x14) becomes `after`,
     * its next word (+0x16) takes the old next of `after`, `after`'s next word becomes `node`, and the old next's prev word
     * becomes `node` when there was one. */
    void InsertAfter(uint32_t after, uint32_t node);
};

void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags); /* 0x4A48A0 */
void CC_THISCALL S4R_CFutureEvents_InsertAfter(CFutureEvents *self, uint32_t after, uint32_t node); /* 0x4A4950 */

#endif
