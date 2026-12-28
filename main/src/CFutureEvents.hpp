/* CFutureEvents.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The future-events list of the game (RTTI name .?AVCFutureEvents@@, vtable 0x5D71A0). Its scalar deleting destructor is
 * 0x4A48A0. The destructor body (0x4A48D0) stores the vtable 0x5D6FE0 at the object. The object is entered at +4 of its
 * allocation: the destructor frees the block at this-4 when bit 0 of the flags is set, and returns that block address.
 *
 * Layout of the object (the offsets are the object's, from this):
 *   +0x00 vtable      the constructor (0x4A4850) stores 0x5D71A8, the primary vptr of CFutureEvents in RTTI; the destructor
 *                     body stores 0x5D6FE0 (the name is a guess). The vptr 0x5D71A0 is at +4 (RTTI offset 4), see subObjectVtable
 *   +0x04 subObjectVtable  the vtable pointer of a sub-object at +4: slot 4 (0x4A48E0) calls its slot 0 (see DeleteSubobjectAt4);
 *                     the other functions do not touch it
 *   +0x08 isSweeping  1 while Sweep runs, 0 when it ends
 *   +0x09 unknown09   3 bytes that these functions do not touch (unknown)
 *   +0x0C usedCount   -1 when stale (Schedule and Sweep set it); Compact recomputes it as the number of event records in use
 *   +0x10 records     0x4000 records of 24 bytes (0x60000 bytes in all, so the object is 0x60010 bytes). Records
 *                     0x22..0x3FFF hold the events; record 1 is the sentinel of the free list (the next word of record 1 is
 *                     the free head, +0x3E); records 2..0x21 are the 32 time buckets (the next word of record 2 + slot is the
 *                     head of bucket slot, +0x56 + slot * 24, the chain that Sweep walks).
 *
 * Evidence: the vtable slots of 0x5D71A0 are 0 deleting destructor, 2 0x4A4C50 (a load: it reads the count and then the
 * 0x60000 bytes of the table, between the chunk tags 0x67127912 and 0x75903184), 3 0x4A4D20 (the save of the same table),
 * 5 Schedule (+0x14 of the vtable), 6 Sweep (+0x18), 7 ReturnZeroSlot7 (+0x1C). Schedule's callers are not found yet (they call
 * through the vtable).
 */
#ifndef S4R_CFUTUREEVENTS_HPP
#define S4R_CFUTUREEVENTS_HPP

#include "WrapperTrace.hpp"
#include "msvc6.h"
#include "FutureEventKind.hpp"

class CFutureEvents {
public:
    /* One record of the table: 24 bytes, at records[index]. The layout is the one Schedule writes. */
    struct Record {
        uint8_t kind;         /* +0x00: the kind (the low byte of Schedule's kind); 0 = free record */
        uint8_t reserved01;   /* +0x01: never written by these functions */
        uint16_t objectId;    /* +0x02: the id of the object the event belongs to (an index of CObjectList) */
        uint32_t objectStamp; /* +0x04: the object's dword +4 when objectId names an object, else 0; Sweep expires the record when
                               * the object's dword differs (the object changed) */
        uint32_t dueTick;     /* +0x08: the clock tick at which the event is due (Schedule: tick + delay); Sweep expires it when not after the tick */
        uint32_t arg4;        /* +0x0C: the fourth value of Schedule (its meaning is not known) */
        uint32_t arg5;        /* +0x10: the fifth value of Schedule (its meaning is not known) */
        uint16_t prev;        /* +0x14: the previous record of the list (0 = none) */
        uint16_t next;        /* +0x16: the next record of the list (0 = none) */

        /* 0x4A4D90 (thiscall, no stack argument, ret; the name is a guess): when objectId is not 0 and the object of that id
         * (CObjectList) has one of the flag bits 0x3001000, its flags become (flags | arg4) & ~arg5. No null test, as the original. */
        void ApplyFlagsToObject();
        /* 0x4A4DD0 (thiscall, no stack argument, ret; the name is a guess): when objectId is not 0, arg4 is above 0 and the object
         * of that id has the flag bits 0x3000000, its vtable slot 7 (NotifyWithValue, 0x472910) is called with (arg4, arg5). */
        void NotifyObjectIfFlagged();
        /* 0x4A4E10 (thiscall, no stack argument, ret; returns the eax of the call; the name is a guess): calls 0x4B7850 (cdecl,
         * three arguments: objectId, arg4, arg5; the caller pops them) and returns what it leaves in eax. */
        int32_t ForwardToGlobal4B7850();
        /* 0x4A5350 (expiry handler of kind 5, ExpireHandlers()[5]; thiscall, no stack argument, ret; the name is a guess): when
         * objectId is not 0 and the object of that id is a building (kind 8), CBuilding::Demolish runs on it. The original jumps to
         * Demolish, so its eax (the slot 11 result) is returned by the original only; the only caller, Sweep, discards it. */
        void DemolishBuildingObject();
        /* 0x4A5380 (expiry handler of kind 6, ExpireHandlers()[6]; thiscall, no stack argument, ret; the name is a guess): when
         * objectId is not 0, the object of that id has kind 2 or 4 and the flag bit 0x2000000, the function 0x469EA0 (thiscall, two
         * stack arguments arg4 and arg5, ret 8; not named yet) runs on that object. */
        void CallVehicleFlagged469EA0();
        /* 0x4A53D0 (expiry handler of kind 7, ExpireHandlers()[7]; thiscall, no stack argument, ret; the name is a guess):
         * CAnimalManager::Instance().CountQuota4 with the two 16-bit halves of arg4 (x, then y) and of arg5 (x, then y). The result
         * is discarded, as the only caller, Sweep, does. */
        void CountAnimalQuotaAtPoints();
        /* 0x4A4E30 (expiry handler of kind 4; thiscall; plain ret): arg4 is a packed position (x low, y high), arg5 has a ring index
           in its low word and a value in its high word. See the .cpp. */
        void ApplyToRing();
    };

    /* record indices of the table (the layout comment above) */
    enum : uint32_t {
        FreeSentinelRecord = 1,     /* its next word is the free head */
        FirstBucketRecord = 2,      /* the next word of record FirstBucketRecord + slot is the head of that time bucket */
        BucketCount = 0x20,         /* the time buckets: slot = tick & 0x1F (the mask is a bit operation) */
        FirstEventRecord = 0x22,    /* the first record that holds an event (records 0x22..0x3FFF) */
        LastEventRecord = 0x3FFF,
        RecordCount = 0x4000,
    };

    /* 0x4A48D0 (thiscall, no stack argument): stores the vtable 0x5D6FE0 at this (the vtable word). */
    void DtorBody();

    /* 0x4A48E0 (vtable slot 4 of 0x5D71A0; thiscall, no stack argument, ret): the sub-object at +4 is deleted through its
     * vtable: its slot 0 is called with the sub-object as this and flags 1. The null test of this is in the thunk. */
    void DeleteSubobjectAt4();

    /* 0x4A4D20 (vtable slot 3 of 0x5D71A0; stdcall: this is the first stack argument, the stream the second; ret 8): writes the
     * table: the chunk tag 0x67127912, the count -1, the count 0x60000, the 0x60000 bytes of records, the end tag 0x75903184. */
    void Save(void *stream);

    /* 0x4A4C50 (vtable slot 2 of 0x5D71A0; stdcall, the same arguments; ret 8): reads the table back (the count rules are in
     * CFutureEvents.cpp). A count below 0 or above 0x3FDE throws the invalid-map exception (0x5B0280, info 0x60C650). */
    void Load(void *stream);

    /* 0x4A48A0 (vtable slot 0 of 0x5D71A0; thiscall, one stack argument; ret 4): runs DtorBody, frees the block at this-4
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns the block address (this-4) on both paths. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x4A4950 (thiscall, two stack arguments, ret 8; the name is a guess): links the record `node` after the record `after`
     * in the list: node.prev = after, node.next takes the old next of `after`, after.next = node, and the old next's prev
     * becomes node when there was one. */
    void InsertAfter(uint32_t after, uint32_t node);

    /* 0x4A49A0 (thiscall, one stack argument, ret 4; the name is a guess): removes the record `index` from its list. Its
     * prev and next are joined around it, the neighbours' words are updated when they exist, and both words of the removed
     * record are cleared to 0. */
    void UnlinkRecord(uint32_t index);

    /* 0x4A4A90 (vtable slot 6 of 0x5D71A0; thiscall, no stack argument, ret): the expiry sweep. It walks the bucket chain of the
     * current clock slot (tick & 0x1F, tick = game::CGameClock::Instance().GetTick()). A record expires when its object (CObjectList
     * at objectId) has an object stamp that differs from objectStamp, or when its dueTick is not after the tick; an expired
     * record of kind below 10 first runs the handler at ExpireHandlers()[kind] (its name is not known). Expired records are unlinked
     * and moved behind the free sentinel. isSweeping is 1 while the sweep runs. */
    void Sweep();

    /* 0x4A4A00 (vtable slot 5 of 0x5D71A0; thiscall, five stack arguments, ret 0x14; returns bool; the name is a guess):
     * takes the free-list head and fills it: kind = kind (the low byte), dueTick = clock tick + delay, objectId, objectStamp =
     * that object's dword +4 (0 when none), firstValue and secondValue. It is then inserted into the bucket of its dueTick. False when kind
     * is 0 or the free list is empty. */
    bool Schedule(FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t firstValue, uint32_t secondValue);

    /* the same through vtable slot 3 of 0x5D71A8 */
    bool CallSchedule(FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t firstValue, uint32_t secondValue)
    {
        S4R_COUNT_WRAPPER(CFutureEvents_Schedule);
        if (S4R_WRAPPER_VIRTUAL(CFutureEvents_Schedule))
            return reinterpret_cast<uint8_t (CC_THISCALL *)(void *, FutureEventKind, uint32_t, uint32_t, uint32_t, uint32_t)>(
                       VFUNC(this, 3))(this, kind, delay, objectId, firstValue, secondValue) != 0;
        return Schedule(kind, delay, objectId, firstValue, secondValue);
    }

    /* 0x4A4B40 (thiscall, no stack argument, ret; returns int; the name is a guess): when usedCount is not negative, it is
     * returned as it is. Otherwise it packs the used event records into the low indices (the free slots below the highest
     * used record are filled by moving that record down, and the buckets are relinked) and sets usedCount to the number of
     * event records in use. */
    int32_t Compact();

    /* 0x4A4D70 (vtable slot 7 of 0x5D71A0; thiscall, one stack argument; ret 4): returns 0. The name is a guess. */
    int32_t ReturnZeroSlot7(int32_t unused);

    /* 0x4A4850 (thiscall, no stack argument, ret; returns this): the constructor. Its listing first stores the CBBObject vptr
     * 0x5D6FE0 at +4 and then overwrites it: the final state is vtable 0x5D71A8 at +0 and 0x5D71A0 at +4, and Init runs last.
     * The rebuild writes only the final state. */
    CFutureEvents *Construct();

    /* 0x4A47F0 (cdecl, no argument, ret 0): allocates a block of sizeof(CFutureEvents) (operator new 0x5B0242) and constructs it;
     * returns the object, or 0 when the allocation fails. Defined in CFutureEvents_Create.cpp. */
    static CFutureEvents *Create();

    /* 0x6501BC: the expiry handlers of the kinds below 10 (FutureEventKind), one thiscall function per kind on a Record (no
     * stack argument, ret; the names are not known yet). Sweep runs the handler of a record's kind before it expires the record. */
    static void *const *ExpireHandlers() { return reinterpret_cast<void *const *>(EXE_ADDRESS(0x006501BC)); }

    /* 0x4A48F0 (thiscall, no stack argument, ret; the name is a guess): clears the 0x60000 bytes of the record table, sets
     * isSweeping to 0 and usedCount to -1, and chains the event records: the free head is FirstEventRecord, record
     * FirstEventRecord has prev FreeSentinelRecord and next FirstEventRecord + 1, each record i in the middle of the range has
     * prev i - 1 and next i + 1, and the prev word of the last record is LastEventRecord - 1. */
    void Init();

    /* the record at index (0..0x3FFF) */
    Record &Rec(uint32_t index) { return records[index]; }
    /* the head of the free list: the next word of the sentinel record (+0x3E) */
    uint16_t &FreeHead() { return records[FreeSentinelRecord].next; }
    /* the head of the time bucket slot: the next word of record FirstBucketRecord + slot (+0x56 + slot * 24) */
    uint16_t &BucketHead(uint32_t slot) { return records[FirstBucketRecord + slot].next; }

    /* the fields (see the layout above) */
    const void *vtable;
    uint32_t subObjectVtable; /* the sub-object's vptr (0x5D71A0), see the layout above */
    uint8_t isSweeping;
    uint8_t unknown09[3];
    int32_t usedCount;
    Record records[RecordCount];
};

CFutureEvents *CC_THISCALL S4R_CFutureEvents_DtorBody(CFutureEvents *self); /* 0x4A48D0 */
void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags); /* 0x4A48A0 */
void CC_THISCALL S4R_CFutureEvents_DeleteSubobjectAt4(CFutureEvents *self); /* 0x4A48E0 */
void CC_STDCALL S4R_CFutureEvents_Load(CFutureEvents *self, void *stream); /* 0x4A4C50 */
void CC_STDCALL S4R_CFutureEvents_Save(CFutureEvents *self, void *stream); /* 0x4A4D20 */
void CC_THISCALL S4R_CFutureEvents_InsertAfter(CFutureEvents *self, uint32_t after, uint32_t node); /* 0x4A4950 */
void CC_THISCALL S4R_CFutureEvents_UnlinkRecord(CFutureEvents *self, uint32_t index); /* 0x4A49A0 */
void CC_THISCALL S4R_CFutureEvents_Sweep(CFutureEvents *self); /* 0x4A4A90 */
int32_t CC_THISCALL S4R_CFutureEvents_Compact(CFutureEvents *self); /* 0x4A4B40 */
void CC_THISCALL S4R_CFutureEvents_Init(CFutureEvents *self); /* 0x4A48F0 */
CFutureEvents *CC_THISCALL S4R_CFutureEvents_Construct(CFutureEvents *self); /* 0x4A4850 (ret; returns this) */
CFutureEvents *CC_CDECL S4R_CFutureEvents_Create(void); /* 0x4A47F0 (cdecl, no argument, ret 0; returns the object or 0) */
int32_t CC_THISCALL S4R_CFutureEvents_ReturnZeroSlot7(CFutureEvents *self, int32_t unused); /* 0x4A4D70 */
void CC_THISCALL S4R_CFutureEvents_Record_ApplyFlagsToObject(CFutureEvents::Record *self); /* 0x4A4D90 */
void CC_THISCALL S4R_CFutureEvents_Record_NotifyObjectIfFlagged(CFutureEvents::Record *self); /* 0x4A4DD0 */
int32_t CC_THISCALL S4R_CFutureEvents_Record_ForwardToGlobal4B7850(CFutureEvents::Record *self); /* 0x4A4E10 */
void CC_THISCALL S4R_CFutureEvents_Record_DemolishBuildingObject(CFutureEvents::Record *self); /* 0x4A5350 */
void CC_THISCALL S4R_CFutureEvents_Record_CallVehicleFlagged469EA0(CFutureEvents::Record *self); /* 0x4A5380 */
void CC_THISCALL S4R_CFutureEvents_Record_ApplyToRing(CFutureEvents::Record *self); /* 0x4A4E30 */
void CC_THISCALL S4R_CFutureEvents_Record_CountAnimalQuotaAtPoints(CFutureEvents::Record *self); /* 0x4A53D0 */
bool CC_THISCALL S4R_CFutureEvents_Schedule(CFutureEvents *self, FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t firstValue, uint32_t secondValue); /* 0x4A4A00 */

/* pins the layout of the object and of its record (the game's constructor and the Save/Load code depend on it) */
static_assert(offsetof(CFutureEvents, vtable) == 0x00, "vtable");
static_assert(offsetof(CFutureEvents, subObjectVtable) == 0x04, "subObjectVtable");
static_assert(offsetof(CFutureEvents, isSweeping) == 0x08, "isSweeping");
static_assert(offsetof(CFutureEvents, unknown09) == 0x09, "unknown09");
static_assert(offsetof(CFutureEvents, usedCount) == 0x0C, "usedCount");
static_assert(offsetof(CFutureEvents, records) == 0x10, "records");
static_assert(sizeof(CFutureEvents) == 0x60010, "the table is 0x4000 records of 24 bytes");
static_assert(sizeof(CFutureEvents::Record) == 0x18, "a record is 24 bytes");
static_assert(offsetof(CFutureEvents::Record, kind) == 0x00, "kind");
static_assert(offsetof(CFutureEvents::Record, objectId) == 0x02, "objectId");
static_assert(offsetof(CFutureEvents::Record, objectStamp) == 0x04, "objectStamp");
static_assert(offsetof(CFutureEvents::Record, dueTick) == 0x08, "dueTick");
static_assert(offsetof(CFutureEvents::Record, arg4) == 0x0C, "arg4");
static_assert(offsetof(CFutureEvents::Record, arg5) == 0x10, "arg5");
static_assert(offsetof(CFutureEvents::Record, prev) == 0x14, "prev");
static_assert(offsetof(CFutureEvents::Record, next) == 0x16, "next");

#endif
