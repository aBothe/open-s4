/**
 * @file CFutureEvents.cpp
 * @brief CFutureEvents (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CFutureEvents.cpp - the deleting destructor of CFutureEvents (0x4A48A0). The body (0x4A48D0) stores the vtable 0x5D6FE0.
 * The original computes the store address as (this == 4 ? 0 : this), a compiled null check on the pointer adjustment; the
 * rebuild stores at this directly, which differs only for the impossible object address 4, where the original faults.
 * The block freed is this-4, and the destructor returns the block address on both paths.
 */
#include "s4.h"
#include "CFutureEvents.hpp"
#include "game/CGameClock.hpp"

/* the base vtable stored by the body (the same as CLogic's base vtable) */
#define VTBL_CFutureEvents_Base ((const void *)0x005D6FE0)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

void CFutureEvents::DtorBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CFutureEvents_Base;
}

void *CFutureEvents::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    void *block = reinterpret_cast<uint8_t *>(this) - 4;
    if (flags & 1)
        OPERATOR_DELETE(block);
    return block;
}

void *CC_THISCALL S4R_CFutureEvents_DeletingDestructor(CFutureEvents *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A4950 (thiscall, two stack arguments, ret 8): the records are 24 bytes, at this + 0x10 + index * 24. Within a record the
 * prev word is at +0x14 and the next word at +0x16. Only the low words of the arguments are used. The old next of `after` is
 * read before any store, as in the original. */
void CFutureEvents::InsertAfter(uint32_t after, uint32_t node)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    const uint16_t a = static_cast<uint16_t>(after);
    const uint16_t n = static_cast<uint16_t>(node);
    uint8_t *const nodeRec = base + 0x10 + static_cast<uintptr_t>(n) * 24;
    uint8_t *const afterRec = base + 0x10 + static_cast<uintptr_t>(a) * 24;
    *reinterpret_cast<uint16_t *>(nodeRec + 0x14) = a;
    const uint16_t old = *reinterpret_cast<const uint16_t *>(afterRec + 0x16);
    *reinterpret_cast<uint16_t *>(nodeRec + 0x16) = old;
    *reinterpret_cast<uint16_t *>(afterRec + 0x16) = n;
    if (old != 0)
        *reinterpret_cast<uint16_t *>(base + 0x10 + static_cast<uintptr_t>(old) * 24 + 0x14) = n;
}

void CC_THISCALL S4R_CFutureEvents_InsertAfter(CFutureEvents *self, uint32_t after, uint32_t node)
{
    self->InsertAfter(after, node);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A49A0 (thiscall, one stack argument, ret 4): the record address uses the full index, the link words are 16-bit. A zero
 * prev or next word means no neighbour. */
void CFutureEvents::UnlinkRecord(uint32_t index)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint8_t *const rec = base + 0x10 + static_cast<uintptr_t>(index) * 24;
    const uint16_t prev = *reinterpret_cast<const uint16_t *>(rec + 0x14);
    const uint16_t next = *reinterpret_cast<const uint16_t *>(rec + 0x16);
    if (prev != 0)
        *reinterpret_cast<uint16_t *>(base + 0x10 + static_cast<uintptr_t>(prev) * 24 + 0x16) = next;
    if (next != 0)
        *reinterpret_cast<uint16_t *>(base + 0x10 + static_cast<uintptr_t>(next) * 24 + 0x14) = prev;
    *reinterpret_cast<uint16_t *>(rec + 0x14) = 0;
    *reinterpret_cast<uint16_t *>(rec + 0x16) = 0;
}

void CC_THISCALL S4R_CFutureEvents_UnlinkRecord(CFutureEvents *self, uint32_t index)
{
    self->UnlinkRecord(index);
    S4R_NO_TAIL_JUMP();
}

/* the shared object table (a pointer per id, 0 = none); the tick is game::CGameClock::Tick(), which reads the dword at +0x20
 * of the object whose pointer is at 0xA32A04 */
#define FUTURE_OBJECT_TABLE ((uint8_t *const *)0x00738A4C)
/* the handler table of the expired kinds: ten thiscall functions, one per kind below 10 (the names are not known yet) */
#define FUTURE_EXPIRE_HANDLERS ((void *const *)0x006501BC)

/* 0x4A4A90 (thiscall, no stack argument, ret): see the header. The chain walk is the original's; the record fields are read as
 * the words and dwords at the offsets given there. */
void CFutureEvents::Sweep()
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    base[8] = 1;
    *reinterpret_cast<int32_t *>(base + 0xC) = -1;
    const uint32_t now = static_cast<uint32_t>(game::CGameClock::Tick());
    const uint32_t slot = now & 0x1F;
    uint16_t cur = *reinterpret_cast<const uint16_t *>(base + 0x56 + slot * 24);
    if (cur == 0) {
        base[8] = 0;
        return;
    }
    for (;;) {
        uint8_t *const rec = base + 0x10 + static_cast<uintptr_t>(cur) * 24;
        const uint16_t objId = *reinterpret_cast<const uint16_t *>(rec + 2);
        bool expire;
        /* the object's dword +4 (0 when the id has no object) must equal the record's dword +4 when the id is set */
        const uint8_t *obj = (objId != 0) ? FUTURE_OBJECT_TABLE[objId] : nullptr;
        const uint32_t objWord = (obj != nullptr) ? *reinterpret_cast<const uint32_t *>(obj + 4) : 0u;
        if (objId != 0 && objWord != *reinterpret_cast<const uint32_t *>(rec + 4)) {
            expire = true;
        } else if (*reinterpret_cast<const uint32_t *>(rec + 8) > now) {
            expire = false;
        } else {
            const uint8_t kind = rec[0];
            if (kind < 10)
                reinterpret_cast<void(CC_THISCALL *)(void *)>(FUTURE_EXPIRE_HANDLERS[kind])(rec);
            expire = true;
        }
        const uint16_t next = *reinterpret_cast<const uint16_t *>(rec + 0x16);
        if (expire) {
            rec[0] = 0;
            UnlinkRecord(cur);
            InsertAfter(1, cur);
        }
        cur = next;
        if (cur == 0)
            break;
    }
    base[8] = 0;
}

void CC_THISCALL S4R_CFutureEvents_Sweep(CFutureEvents *self)
{
    self->Sweep();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A4A00 (thiscall, five stack arguments, ret 0x14): see the header. The record's kind byte takes the low byte of kind. */
bool CFutureEvents::Schedule(FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t arg4, uint32_t arg5)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<int32_t *>(base + 0xC) = -1;
    if (kind == FutureEventKind::None)
        return false;
    const uint16_t head = *reinterpret_cast<const uint16_t *>(base + 0x3E);
    if (head == 0)
        return false;
    const uint32_t time = static_cast<uint32_t>(game::CGameClock::Tick()) + delay;
    UnlinkRecord(head);
    InsertAfter((time & 0x1Fu) + 2u, head);
    uint8_t *const rec = base + 0x10 + static_cast<uintptr_t>(head) * 24;
    /* the object's dword +4 (0 when the id has no object or the id is 0) */
    uint32_t objWord = 0;
    if (objectId != 0) {
        const uint8_t *obj = FUTURE_OBJECT_TABLE[objectId];
        if (obj != nullptr)
            objWord = *reinterpret_cast<const uint32_t *>(obj + 4);
    }
    rec[0] = static_cast<uint8_t>(kind);  /* the low byte only, as in the original */
    *reinterpret_cast<uint16_t *>(rec + 2) = static_cast<uint16_t>(objectId);
    *reinterpret_cast<uint32_t *>(rec + 4) = objWord;
    *reinterpret_cast<uint32_t *>(rec + 8) = time;
    *reinterpret_cast<uint32_t *>(rec + 0xC) = arg4;
    *reinterpret_cast<uint32_t *>(rec + 0x10) = arg5;
    return true;
}

bool CC_THISCALL S4R_CFutureEvents_Schedule(CFutureEvents *self, FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t arg4, uint32_t arg5)
{
    const bool r = self->Schedule(kind, delay, objectId, arg4, arg5);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A4B40 (thiscall, no stack argument, ret): see the header. Records are 24 bytes at this + 0x10 + index * 24; kind byte 0 = free. */
int32_t CFutureEvents::Compact()
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    auto rec = [base](uint32_t i) { return base + 0x10 + static_cast<uintptr_t>(i) * 24; };
    auto ended = [this](uint32_t hi) {
        const int32_t r = static_cast<int32_t>(hi) - 0x21;
        *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + 0xC) = r;
        return r;
    };
    if (*reinterpret_cast<const int32_t *>(base + 0xC) >= 0)
        return *reinterpret_cast<const int32_t *>(base + 0xC);

    /* hi: from 0x3FFF down to 0x22 for a used record */
    uint32_t hi = 0x3FFF;
    while (rec(hi)[0] == 0) {
        --hi;
        if (hi < 0x22u) {
            *reinterpret_cast<int32_t *>(base + 0xC) = 0;
            return 0;
        }
    }

    uint32_t lo = 0x22;
    for (;;) {
        /* lo: from the current lo up to a free record; the walk ends when lo meets hi */
        if (rec(lo)[0] != 0) {
            do {
                ++lo;
                if (lo >= hi)
                    return ended(hi);
            } while (rec(lo)[0] != 0);
        }
        /* hi: down to a used record; the walk ends when lo meets hi */
        if (rec(hi)[0] == 0) {
            do {
                --hi;
                if (lo >= hi)
                    return ended(hi);
            } while (rec(hi)[0] == 0);
        }
        UnlinkRecord(lo);
        UnlinkRecord(hi);
        const uint32_t slot = *reinterpret_cast<const uint32_t *>(rec(hi) + 8) & 0x1Fu;
        uint8_t *const dst = rec(lo);
        uint8_t *const src = rec(hi);
        for (int k = 0; k < 24; ++k)
            dst[k] = src[k];
        for (int k = 0; k < 24; ++k)
            src[k] = 0;
        InsertAfter(1, hi);
        InsertAfter(slot + 2, lo);
        --hi;
    }
}

int32_t CC_THISCALL S4R_CFutureEvents_Compact(CFutureEvents *self)
{
    const int32_t r = self->Compact();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A48F0 (thiscall, no stack argument, ret): see the header. */
void CFutureEvents::Init()
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(this);
    uint32_t *const dwords = reinterpret_cast<uint32_t *>(base + 0x10);
    for (uint32_t k = 0; k < 0x18000u; ++k)
        dwords[k] = 0;
    base[8] = 0;
    *reinterpret_cast<int32_t *>(base + 0xC) = -1;
    auto rec = [base](uint32_t i) { return base + 0x10 + static_cast<uintptr_t>(i) * 24; };
    *reinterpret_cast<uint16_t *>(base + 0x3E) = 0x22;
    *reinterpret_cast<uint16_t *>(rec(0x22) + 0x14) = 1;
    *reinterpret_cast<uint16_t *>(rec(0x22) + 0x16) = 0x23;
    for (uint32_t i = 0x23; i < 0x3FFFu; ++i) {
        *reinterpret_cast<uint16_t *>(rec(i) + 0x14) = static_cast<uint16_t>(i - 1);
        *reinterpret_cast<uint16_t *>(rec(i) + 0x16) = static_cast<uint16_t>(i + 1);
    }
    *reinterpret_cast<uint16_t *>(rec(0x3FFF) + 0x14) = 0x3FFE;
}

void CC_THISCALL S4R_CFutureEvents_Init(CFutureEvents *self)
{
    self->Init();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A4D70 (vtable slot 7 of 0x5D71A0; thiscall, one stack argument; ret 4): returns 0 */
int32_t CFutureEvents::ReturnZeroSlot7(int32_t unused)
{
    (void)unused;
    return 0;
}

int32_t CC_THISCALL S4R_CFutureEvents_ReturnZeroSlot7(CFutureEvents *self, int32_t unused)
{
    const int32_t result = self->ReturnZeroSlot7(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}
