/* CFutureEvents.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The future-events list of the game (RTTI name .?AVCFutureEvents@@, vtable 0x5D71A0). Its scalar deleting destructor is
 * 0x4A48A0. The destructor body (0x4A48D0) stores the vtable 0x5D6FE0 at the object. The object is entered at +4 of its
 * allocation: the destructor frees the block at this-4 when bit 0 of the flags is set, and returns that block address.
 */
#ifndef S4R_CFUTUREEVENTS_HPP
#define S4R_CFUTUREEVENTS_HPP

#include "msvc6.h"
#include "FutureEventKind.hpp"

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
     * +0x20 of the clock object whose pointer is at 0xA32A04, read through game::CGameClock::Tick). A record expires when its object (the table 0x738A4C at its word +2) has another dword +4, or
     * when its time (dword +8) is not after the tick; an expired record of kind below 10 first runs the handler at 0x6501BC[kind].
     * Expired records are unlinked and moved behind record 1. The flag byte +8 is 1 while the sweep runs and 0 when it ends. */
    void Sweep();

    /* 0x4A4A00 (thiscall, five stack arguments, ret 0x14; the name is a guess; returns bool): takes the free-list head (the
     * next word of record 1, at this+0x3E) and fills it: kind = kind (the low byte), the time = clock tick + delay, the object id
     * (word +2) = objectId with the dword +4 = that object's dword +4 (0 when none), dword +0xC = arg4, dword +0x10 = arg5. It is
     * then inserted after record (time & 0x1F) + 2, the bucket that Sweep reads. False when kind is 0 or the free list is empty. */
    bool Schedule(FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t arg4, uint32_t arg5);

    /* 0x4A4B40 (thiscall, no stack argument, ret; returns int; the name is a guess): when the dword +0xC is not negative, it is
     * returned as it is. Otherwise it looks for the highest used record at index 0x22 or above (the records 0x22..0x3FFF, of which
     * kind byte 0 is free). With none, +0xC becomes 0 and the result 0. Else it walks up from index 0x22 to a free record (lo) and
     * down from the used record (hi); each pair moves the used record into the free slot (its 24 bytes, then zero at hi), links
     * hi after record 1 and lo into the bucket of its time (the low 5 bits of the time, + 2). The walk ends when lo meets hi; the
     * result and +0xC become hi - 0x21. */
    int32_t Compact();

    /* 0x4A4D70 (vtable slot 7 of 0x5D71A0; thiscall, one stack argument; ret 4): returns 0. The name is a guess. */
    int32_t ReturnZeroSlot7(int32_t unused);
    /* 0x4A48F0 (thiscall, no stack argument, ret; the name is a guess): clears the 0x60000 bytes of the record table (this + 0x10),
     * sets byte +8 to 0 and dword +0xC to -1, and chains the records 0x22..0x3FFF into the free list: the free head word (+0x3E,
     * the next word of record 1) is 0x22, record 0x22 has prev 1 and next 0x23, each record i in 0x23..0x3FFE has prev i - 1 and
     * next i + 1, and the prev word of record 0x3FFF is 0x3FFE. */
    void Init();
};

void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags); /* 0x4A48A0 */
void CC_THISCALL S4R_CFutureEvents_InsertAfter(CFutureEvents *self, uint32_t after, uint32_t node); /* 0x4A4950 */
void CC_THISCALL S4R_CFutureEvents_UnlinkRecord(CFutureEvents *self, uint32_t index); /* 0x4A49A0 */
void CC_THISCALL S4R_CFutureEvents_Sweep(CFutureEvents *self); /* 0x4A4A90 */
int32_t CC_THISCALL S4R_CFutureEvents_Compact(CFutureEvents *self); /* 0x4A4B40 */
void CC_THISCALL S4R_CFutureEvents_Init(CFutureEvents *self); /* 0x4A48F0 */
int32_t CC_THISCALL S4R_CFutureEvents_ReturnZeroSlot7(CFutureEvents *self, int32_t unused); /* 0x4A4D70 */
bool CC_THISCALL S4R_CFutureEvents_Schedule(CFutureEvents *self, FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t arg4, uint32_t arg5); /* 0x4A4A00 */

#endif
