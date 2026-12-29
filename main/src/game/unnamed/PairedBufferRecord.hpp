/* game/unnamed/PairedBufferRecord.hpp - a 0x2C-byte record with two raw buffers (no class name is known; the name describes
   the layout). The array of 350 records at 0x72E148 is built by 0x454960 (constructor 0x4549C0, element destructor
   0x4549F0). The two buffers are plain blocks, not strings: the destructor frees them without a reference count. */
#ifndef S4R_GAME_UNNAMED_PAIREDBUFFERRECORD_HPP
#define S4R_GAME_UNNAMED_PAIREDBUFFERRECORD_HPP

#include "msvc6.h"

namespace game::unnamed {

struct PairedBufferRecord {
    uint8_t unknown00[8];   /* +0x00: not read by the destructor */
    uint8_t unknown08[4];   /* +0x08: set by the constructor, not read by the destructor */
    void   *firstBegin;     /* +0x0C */
    void   *firstEnd;       /* +0x10 */
    void   *firstCapacity;  /* +0x14 */
    uint8_t unknown18[4];   /* +0x18: set by the constructor, not read by the destructor */
    void   *secondBegin;    /* +0x1C */
    void   *secondEnd;      /* +0x20 */
    void   *secondCapacity; /* +0x24 */
    uint8_t unknown28[4];   /* +0x28: the record is 0x2C bytes */

    /* 0x4549C0 (thiscall, no arguments; ret 0; returns this): the constructor. Both vectors start empty: the allocator bytes at +0x08
       and +0x18 hold the top byte of the entry ecx in the original (no code reads an empty allocator); written as 0 here. */
    PairedBufferRecord *Construct();

    /* 0x4549F0 (thiscall, no arguments; ret 0): frees the second buffer (+0x1C), clears +0x1C..+0x24, then frees the first
       buffer (+0x0C) and clears +0x0C..+0x14. operator delete is called even for a null buffer, as the original does. */
    void Destroy();

    /* 0x454990 (cdecl, no arguments; ret 0): the at-exit destructor of the 350-record array at 0x72E148 (registered by 0x454980).
       Once only: bit 0 of the guard byte at 0x72C448 is set first. The CRT iterator destroys the records, last first, with Destroy. */
    static void DestroyArrayAtExit();
    /* 0x72C448: the guard byte of DestroyArrayAtExit (bit 0) */
    static uint8_t &ArrayDestroyGuard() { static uint8_t guard; return guard; }
};

static_assert(sizeof(PairedBufferRecord) == 0x2C, "PairedBufferRecord is 0x2C bytes");
static_assert(offsetof(PairedBufferRecord, firstBegin) == 0x0C, "firstBegin");
static_assert(offsetof(PairedBufferRecord, secondBegin) == 0x1C, "secondBegin");

} /* namespace game::unnamed */

/* hook thunk of PairedBufferRecord::Destroy (0x4549F0) */
void CC_THISCALL S4R_PairedBufferRecord_Destroy(game::unnamed::PairedBufferRecord *self);
/* hook thunk of PairedBufferRecord::Construct (0x4549C0; thiscall; ret 0; returns self) */
game::unnamed::PairedBufferRecord *CC_THISCALL S4R_PairedBufferRecord_Construct(game::unnamed::PairedBufferRecord *self);
/* 0x454990 (cdecl, no arguments; ret 0): PairedBufferRecord::DestroyArrayAtExit */
void CC_CDECL S4R_PairedBufferRecord_DestroyArrayAtExit(void);

#endif
