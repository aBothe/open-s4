/**
 * @file CStatisticArchive.cpp
 * @brief CStatisticArchive (namespace game::statistics)
 * @details
 *   CStatisticArchive (global at 0x79F3C8, `Instance()`): constructor 0x4BA960, vtable-only constructor 0x4BAA10, Load 0x4BAA20, Save 0x4BAAE0. The atexit stub 0x4BA950 stays original and reaches 0x4BAA10. Read in full.
 */

/* game/statistics/CStatisticArchive.cpp - CStatisticArchive: the constructor (0x4BA960), the vtable-only constructor (0x4BAA10),
 * Load (0x4BAA20, slot 0) and Save (0x4BAAE0, slot 1). The stream is used through the slot layout of CMemStream (io/stream;
 * what the callers pass was not checked):
 * slot 0 reads bytes (stdcall: stream, buf, count), slot 3 reads a dword that must equal the expected value (stdcall:
 * stream, expected), slot 4 writes bytes (stdcall: stream, buf, count) and slot 6 writes a dword (stdcall: stream, value). */
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/statistics/CStatisticArchive.hpp"

#define STREAM_READ(stream, buf, count) \
    (((uint32_t (CC_STDCALL *)(void *, void *, uint32_t))VFUNC((stream), 0))((stream), (buf), (count)))
#define STREAM_READ_EXPECT(stream, value) \
    (((void (CC_STDCALL *)(void *, uint32_t))VFUNC((stream), 3))((stream), (value)))
#define STREAM_WRITE(stream, buf, count) \
    (((void (CC_STDCALL *)(void *, const void *, uint32_t))VFUNC((stream), 4))((stream), (buf), (count)))
#define STREAM_WRITE_DWORD(stream, value) \
    (((void (CC_STDCALL *)(void *, uint32_t))VFUNC((stream), 6))((stream), (value)))

namespace game::statistics {

/* 0x4BA960 (thiscall, no argument): the vtable, the header values, and the three big tables zeroed (rep stosd of
   0x1B90 dwords each); the header values are in the order of the constructor's stores */
CStatisticArchive *CStatisticArchive::Init()
{
    vtable = VTBL_CStatisticArchive;
    tail04 = 0;
    tail10 = 0;
    head10 = 0x10;
    head0C = -1;
    head14 = 0xF;
    head08 = 0;
    head18 = 0;
    __builtin_memset(tableA, 0, sizeof tableA);
    head24 = 0x10;
    head20 = -1;
    head28 = 0x3C;
    head1C = 3;
    head2C = 0;
    __builtin_memset(tableB, 0, sizeof tableB);
    head38 = 0x10;
    head34 = -1;
    head3C = 0xF0;
    head30 = 0xF;
    head40 = 0;
    __builtin_memset(tableC, 0, sizeof tableC);
    head04 = 0xA;
    return this;
}

/* 0x4BAA10 (thiscall, ret 0): the vtable only */
void CStatisticArchive::SetVtableOnly()
{
    StoreVtable(this, VTBL_CStatisticArchive);
}

/* 0x4BAA20 (slot 0): the tag, then a flag; with the flag 1 five dwords (read and not checked), the three big tables
   and the last block */
void CStatisticArchive::Load(void *stream)
{
    STREAM_READ_EXPECT(stream, CSTATISTICARCHIVE_TAG);
    uint32_t flag = 0;
    STREAM_READ(stream, &flag, 4);
    if (flag != 1)
        return;
    /* bug of the original kept: the five dwords are read and not checked (Save writes 9, 0x31, 0x10, 0x10, 0x10) */
    for (int i = 0; i < 5; i++) {
        uint32_t discarded;
        STREAM_READ(stream, &discarded, 4);
    }
    STREAM_READ(stream, tableA, CSTATISTICARCHIVE_BLOCK);
    STREAM_READ(stream, tableB, CSTATISTICARCHIVE_BLOCK);
    STREAM_READ(stream, tableC, CSTATISTICARCHIVE_BLOCK);
    STREAM_READ(stream, &tail04, 0xC4);
}

/* 0x4BAAE0 (slot 1): the tag, the flag 1, then the five dwords 9, 0x31, 0x10, 0x10, 0x10 (the constants of the
   original), then the same blocks as Load */
void CStatisticArchive::Save(void *stream)
{
    static const uint32_t kFiveDwords[5] = { 9, 0x31, 0x10, 0x10, 0x10 };
    STREAM_WRITE_DWORD(stream, CSTATISTICARCHIVE_TAG);
    uint32_t flag = 1;
    STREAM_WRITE(stream, &flag, 4);
    for (int i = 0; i < 5; i++)
        STREAM_WRITE(stream, &kFiveDwords[i], 4);
    STREAM_WRITE(stream, tableA, CSTATISTICARCHIVE_BLOCK);
    STREAM_WRITE(stream, tableB, CSTATISTICARCHIVE_BLOCK);
    STREAM_WRITE(stream, tableC, CSTATISTICARCHIVE_BLOCK);
    STREAM_WRITE(stream, &tail04, 0xC4);
}

} /* namespace game::statistics */

/* 0x4BA960 */
game::statistics::CStatisticArchive *CC_THISCALL S4R_CStatisticArchive_Init(game::statistics::CStatisticArchive *self)
{
    return self->Init();
}

/* 0x4BAA10 */
void CC_THISCALL S4R_CStatisticArchive_SetVtableOnly(game::statistics::CStatisticArchive *self)
{
    self->SetVtableOnly();
}

/* 0x4BAA20 (slot 0) */
void CC_STDCALL S4R_CStatisticArchive_Load(game::statistics::CStatisticArchive *self, void *stream)
{
    self->Load(stream);
}

/* 0x4BAAE0 (slot 1) */
void CC_STDCALL S4R_CStatisticArchive_Save(game::statistics::CStatisticArchive *self, void *stream)
{
    self->Save(stream);
}
