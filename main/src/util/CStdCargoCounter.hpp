/* util/CStdCargoCounter.hpp - the CStdCargoCounter class (RTTI CStdCargoCounter, vtable 0x5D6530 in the exe; the RTTI has no entry
   for it). Its only virtual slot is slot 0, the counter 0x46ABF0, rebuilt as Count: the exe's vehicle code (the slot 45 bodies that
   Vehicles.GetFerryCargoInArea calls) reads the counter's vtable pointer and calls slot 0, so the slot order is kept. The vtable is
   the compiler's; the exe's 0x5D6530 is no longer written. Layout: +0 the vtable pointer, +4 a pointer that Reset frees (Count also
   adds 1 to it, see Count), +8 .. +0x28 counters. The name is a guess. */
#ifndef S4R_CSTDCARGOCOUNTER_HPP
#define S4R_CSTDCARGOCOUNTER_HPP

#include "msvc6.h"

class CStdCargoCounter {
public:
    /* the vtable pointer is stored by the compiler and nothing else; the fields are set by ClearAll (the original did the same) */
    CStdCargoCounter() {}

    /* +4: the pointer freed by Reset (0x5AFEF6) */
    void *buffer;
    /* +8 and +0xC: counters, cleared by Reset */
    uint32_t count8;
    uint32_t countC;
    /* +0x10 .. +0x28: counters, not cleared by Reset (Count only) */
    uint32_t count10;
    uint32_t count14;
    uint32_t count18;
    uint32_t count1C;
    uint32_t count20;
    uint32_t count24;
    uint32_t count28;

    /* 0x46AC80 (thiscall, no arguments; ret): frees the pointer at +4 (through 0x5AFEF6, called even when it is null), then clears
       +4, +8 and +0xC. */
    void Reset();

    /* 0x46ABD0 (thiscall, no arguments; ret 0): zeroes the ten dwords from +4 to +0x28 (the buffer pointer and every counter) without
       freeing anything. The original leaves eax 0 at the ret. The name is a guess. */
    uint32_t ClearAll();

    /* 0x46ABF0 (thiscall, two stack arguments; ret 8), virtual slot 0: counts one event. Every call first adds 1 to +4 (the field
       Reset frees, see the comment on Count in CStdCargoCounter.cpp). kind 1 adds 1 to +8 and reads the byte table at 0x72E0FC by
       index: 0 adds 1 to +0x14; otherwise +0x10 gets 1 and one of +0x18, +0x1C, +0x20, +0x24 gets 1 (by index - 1 through a jump
       table, 0..3 only). kind 4 adds 1 to +0xC and, for index 5, 1 to +0x28. */
    virtual void Count(uint32_t kind, uint32_t index);
};

static_assert(sizeof(CStdCargoCounter) == 0x2C, "CStdCargoCounter: vtable pointer and ten dwords");
static_assert(offsetof(CStdCargoCounter, buffer) == 0x04, "CStdCargoCounter: +4");
static_assert(offsetof(CStdCargoCounter, count28) == 0x28, "CStdCargoCounter: +0x28");

/* the hook entry (thiscall) */
void CC_THISCALL S4R_CStdCargoCounter_Reset(CStdCargoCounter *self);
/* 0x46ABD0 (thiscall; ret 0): the hook of CStdCargoCounter::ClearAll */
uint32_t CC_THISCALL S4R_CStdCargoCounter_ClearAll(CStdCargoCounter *self);
/* the hook entry (thiscall, two stack arguments) */
void CC_THISCALL S4R_CStdCargoCounter_Count(CStdCargoCounter *self, uint32_t kind, uint32_t index);

#endif
