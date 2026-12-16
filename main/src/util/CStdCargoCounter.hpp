/* util/CStdCargoCounter.hpp - the CStdCargoCounter class (RTTI CStdCargoCounter, vtable 0x5D6530; its only code slot is the counter
   0x46ABF0, which is not rebuilt). Layout as far as read: +0 the vtable, +4 a pointer that Reset frees, +8 and +0xC counters (the
   counter 0x46ABF0 keeps more counters up to +0x28). The name is a guess. */
#ifndef S4R_CSTDCARGOCOUNTER_HPP
#define S4R_CSTDCARGOCOUNTER_HPP

#include "msvc6.h"

class CStdCargoCounter {
public:
    /* the vtable pointer (0x5D6530 for CStdCargoCounter itself) */
    uintptr_t vtable;
    /* +4: the pointer freed by Reset (0x5AFEF6) */
    void *buffer;
    /* +8 and +0xC: counters, cleared by Reset */
    uint32_t count8;
    uint32_t countC;

    /* 0x46AC80 (thiscall, no arguments; ret): frees the pointer at +4 (through 0x5AFEF6, called even when it is null), then clears
       +4, +8 and +0xC. */
    void Reset();
};

/* the hook entry (thiscall) */
void CC_THISCALL S4R_CStdCargoCounter_Reset(CStdCargoCounter *self);

#endif
