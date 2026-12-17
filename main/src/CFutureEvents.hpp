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

    /* 0x4A49A0 (thiscall, one stack argument, ret 4; the name is a guess): removes the record `index` from the list at this + 0x10.
     * Its prev word (+0x14) and next word (+0x16) are joined around it, the neighbours' words are updated when they exist, and
     * both words of the removed record are cleared to 0. */
    void UnlinkRecord(uint32_t index);

    /* 0x4A4A90 (thiscall, no stack argument, ret; the name is a guess): the expiry sweep. It walks the chain of records that starts
     * at the bucket word of the current clock slot (the word at this + 0x56 + slot * 24, slot = tick & 0x1F, tick = the dword at
     * +0x20 of the clock 0xA32A04). A record expires when its object (the table 0x738A4C at its word +2) has another dword +4, or
     * when its time (dword +8) is not after the tick; an expired record of kind below 10 first runs the handler at 0x6501BC[kind].
     * Expired records are unlinked and moved behind record 1. The flag byte +8 is 1 while the sweep runs and 0 when it ends. */
    void Sweep();
};

void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags); /* 0x4A48A0 */
void CC_THISCALL S4R_CFutureEvents_InsertAfter(CFutureEvents *self, uint32_t after, uint32_t node); /* 0x4A4950 */
void CC_THISCALL S4R_CFutureEvents_UnlinkRecord(CFutureEvents *self, uint32_t index); /* 0x4A49A0 */
void CC_THISCALL S4R_CFutureEvents_Sweep(CFutureEvents *self); /* 0x4A4A90 */

#endif
