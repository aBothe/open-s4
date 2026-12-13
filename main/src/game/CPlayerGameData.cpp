/**
 * @file CPlayerGameData.cpp
 * @brief CPlayerGameData (namespace game)
 * @details
 *   CPlayerGameData: Load 0x4B89B0 and Save 0x4B89F0 (slots 0 and 1) with their counted-block helpers 0x4B8930 and 0x4B8980. The constructor 0x4F0F90 (EH frame, vtable store) stays original. Read in full.
 */

/* game/CPlayerGameData.cpp - CPlayerGameData: Load (0x4B89B0, slot 0) and Save (0x4B89F0, slot 1), and their counted
 * block helpers LoadBlock (0x4B8930) and SaveBlock (0x4B8980). The stream is the save stream (the CMemStream of
 * io/stream, vtable 0x5C1E90): slot 0 reads bytes (stdcall: stream, buf, count), slot 1 reads a dword between two
 * bounds (stdcall: stream, min, max), slot 4 writes bytes (stdcall: stream, buf, count) and slot 5 writes a dword
 * (stdcall: stream, value). */
#include "s4.h"
#include "game/CPlayerGameData.hpp"

#define STREAM_READ(stream, buf, count) \
    (((uint32_t (CC_STDCALL *)(void *, void *, uint32_t))VFUNC((stream), 0))((stream), (buf), (count)))
#define STREAM_READ_INDEX(stream, min, max) \
    (((uint32_t (CC_STDCALL *)(void *, uint32_t, uint32_t))VFUNC((stream), 1))((stream), (min), (max)))
#define STREAM_WRITE(stream, buf, count) \
    (((void (CC_STDCALL *)(void *, const void *, uint32_t))VFUNC((stream), 4))((stream), (buf), (count)))
#define STREAM_WRITE_DWORD(stream, value) \
    (((void (CC_STDCALL *)(void *, uint32_t))VFUNC((stream), 5))((stream), (value)))

/* 0x4B8930 (stdcall, ret 0xC): reads a dword count between 1 and maxSize, the count of bytes into dst, and zeroes the
   rest of the maxSize bytes */
void CC_STDCALL S4R_CPlayerGameData_LoadBlock(void *stream, void *dst, uint32_t maxSize)
{
    uint32_t count = STREAM_READ_INDEX(stream, 1, maxSize);
    STREAM_READ(stream, dst, count);
    if (count < maxSize)
        __builtin_memset((uint8_t *)dst + count, 0, maxSize - count);
}

/* 0x4B8980 (stdcall, ret 0xC): writes the size as a dword, then the size bytes */
void CC_STDCALL S4R_CPlayerGameData_SaveBlock(void *stream, const void *src, uint32_t size)
{
    STREAM_WRITE_DWORD(stream, size);
    STREAM_WRITE(stream, src, size);
    S4R_NO_TAIL_JUMP();  /* keeps the last call from becoming a tail jump (the ret 0xC is the function's own) */
}

namespace game {

/* 0x4B89B0 (slot 0): the version tag (both bounds the tag), then the two counted blocks */
void CPlayerGameData::Load(void *stream)
{
    STREAM_READ_INDEX(stream, CPLAYERGAMEDATA_TAG, CPLAYERGAMEDATA_TAG);
    S4R_CPlayerGameData_LoadBlock(stream, block08, 0x70);
    S4R_CPlayerGameData_LoadBlock(stream, block78, 8);
}

/* 0x4B89F0 (slot 1): the version tag, then the two counted blocks */
void CPlayerGameData::Save(void *stream)
{
    STREAM_WRITE_DWORD(stream, CPLAYERGAMEDATA_TAG);
    S4R_CPlayerGameData_SaveBlock(stream, block08, 0x70);
    S4R_CPlayerGameData_SaveBlock(stream, block78, 8);
}

} /* namespace game */

/* 0x4B89B0 (slot 0) */
void CC_STDCALL S4R_CPlayerGameData_Load(game::CPlayerGameData *self, void *stream)
{
    self->Load(stream);
}

/* 0x4B89F0 (slot 1) */
void CC_STDCALL S4R_CPlayerGameData_Save(game::CPlayerGameData *self, void *stream)
{
    self->Save(stream);
}
