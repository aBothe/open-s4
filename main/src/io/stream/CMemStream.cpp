/**
 * @file CMemStream.cpp
 * @brief io::stream (class CMemStream, guessed name; the buffered memory stream of the save files, vtable 0x5C1E90)
 * @details
 *   constructors (0x408100, 0x408140, 0x408170, 0x4081A0), destructor (0x408130 with 0x4081E0), write helpers (0x408410, 0x408420, 0x408460, 0x408470), virtual slots 0 (Read), 1 (ReadIndex, 0x4082C0: a dword in a range [min, max], else throw), 2 (ReadDword), 3 (ReadDwordExpect, 0x408340: a dword that must equal the argument, else throw), 4 and 5/6 (writes through the callbacks at +0x14 and +0x18). The logic is in the members of CMemStream; the S4R_CMemStream_* functions at the end are the hook thunks with the original calling conventions. All virtual slots are rebuilt. The overflow path calls the original growth (0x404200) and throw (0x5B0280) with the same exception info, so it is not checked. Tested: a save made with the rebuilt stream (streamtest.exe, 414468 bytes) loads back in the rebuilt game without a crash; the original-code load was run but the original writes no load log lines, so the comparison of the two loads is not done. Save files differ between runs by timing, so no byte comparison. The save writers (0x4E5C50, 0x4E5CD0 and the others) are still original.
 */

/*
 * CMemStream.cpp - the buffered memory stream of the save files; see CMemStream.hpp.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/FileCommon.hpp"
#include "CS4InvalidMapException.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "io/stream/CMemStream.hpp"
#include "util/Adler32.hpp"

using io::stream::CMemStream;

namespace io {
namespace stream {

#define STREAM_VTABLE ((void *)EXE_ADDRESS(0x005C1E90))
#define STREAM_DEFAULT_BYTES ((void *)&CMemStream::DiscardBytes)  /* was 0x408400 */
#define STREAM_DEFAULT_DWORD ((void *)&CMemStream::DiscardDword)  /* was 0x408450 */
#define LIB_FREE           msvc6::OperatorDelete
#define LIB_NEW            msvc6::OperatorNew

/* the overflow path of the original: the exception object is built by 0x404200 and thrown through 0x5b0280 */
static __attribute__((noinline)) void Overflow()
{
    unsigned char ex[0x100];
    reinterpret_cast<CS4InvalidMapException *>(ex)->SetVtableOnlyReturnThis();
    game_CxxThrowException(ex, engine::bbsupport::CBBException::ThrowInfo());
}

/* 0x408100 */
void CMemStream::InitDefault()
{
    vptr = STREAM_VTABLE;
    mode = 0;
    size = 0;
    base = 0;
    cursor = 0;
    cbBytes = STREAM_DEFAULT_BYTES;
    cbDword = STREAM_DEFAULT_DWORD;
}

/* 0x408140: a stream over an existing buffer */
void CMemStream::InitWrap(uint8_t *buf, uint32_t bufSize)
{
    vptr = STREAM_VTABLE;
    mode = 1;
    size = bufSize;
    base = buf;
    cursor = buf;
    cbBytes = STREAM_DEFAULT_BYTES;
    cbDword = STREAM_DEFAULT_DWORD;
}

/* 0x408170: a stream without a buffer */
void CMemStream::InitEmpty()
{
    vptr = STREAM_VTABLE;
    mode = 2;
    size = 0;
    base = 0;
    cursor = 0;
    cbBytes = (void *)S4R_CMemStream_AddSize;   /* 0x408410 */
    cbDword = (void *)S4R_CMemStream_AddFour;   /* 0x408460 */
}

/* 0x4081a0: a stream that owns its buffer (the size is the mode: 3, or 4 when wide) */
void CMemStream::InitOwned(bool wide)
{
    vptr = STREAM_VTABLE;
    mode = wide ? 4 : 3;
    base = (uint8_t *)LIB_NEW(size);
    cursor = base;
    cbBytes = (void *)S4R_CMemStream_WriteBytes; /* 0x408420 */
    cbDword = (void *)S4R_CMemStream_WriteDword; /* 0x408470 */
}

/* 0x408130 + 0x4081e0: the owned buffer is freed when its mode is 4 */
void CMemStream::Dtor()
{
    vptr = STREAM_VTABLE;
    ResetBuffer();
}

/* 0x4081E0 (thiscall, no arguments; ret 0; no vptr store): the owned buffer is freed when its mode is 4, then the fields are
   zeroed and the two callbacks go back to the do-nothing defaults. */
void CMemStream::ResetBuffer()
{
    if (mode == 4 && base)
        LIB_FREE(base);
    mode = 0;
    size = 0;
    base = 0;
    cursor = 0;
    cbBytes = STREAM_DEFAULT_BYTES;
    cbDword = STREAM_DEFAULT_DWORD;
}

/* 0x408410: the size grows by n */
void CMemStream::CountBytes(uint32_t n)
{
    size += n;
}

/* 0x408420: writes n bytes from src at the cursor */
void CMemStream::StoreBytes(const void *src, uint32_t n)
{
    unsigned char *dst = cursor;
    const unsigned char *s = (const unsigned char *)src;
    for (uint32_t i = 0; i < n; i++)
        dst[i] = s[i];
    cursor += n;
}

/* 0x408400 (fastcall, one stack argument; ret 4): the default bytes callback, does nothing */
void CC_FASTCALL CMemStream::DiscardBytes(CMemStream *, const void *, uint32_t)
{
}

/* 0x408450 (fastcall; plain ret): the default dword callback, does nothing */
void CC_FASTCALL CMemStream::DiscardDword(CMemStream *, uint32_t)
{
}

/* 0x408460: the size grows by four */
void CMemStream::CountDword()
{
    size += 4;
}

/* 0x408470: writes a dword at the cursor */
void CMemStream::StoreDword(uint32_t v)
{
    *(uint32_t *)cursor = v;
    cursor += 4;
}

/* slot 0 (0x408220): copies n bytes from the cursor to dst; overflow of the size throws */
void CMemStream::ReadSlot(void *dst, uint32_t n)
{
    if ((uint32_t)(cursor - base) + n > size)
        Overflow();
    unsigned char *s = cursor;
    unsigned char *d = (unsigned char *)dst;
    for (uint32_t i = 0; i < n; i++)
        d[i] = s[i];
    cursor += n;
}

/* slot 2 (0x408280): a dword from the cursor */
uint32_t CMemStream::ReadDwordSlot()
{
    if ((uint32_t)(cursor - base) + 4 > size)
        Overflow();
    uint32_t v = *(uint32_t *)cursor;
    cursor += 4;
    return v;
}

/* slot 1 (0x4082c0): a dword from the cursor that must lie in [minValue, maxValue]; otherwise the original
 * throws (the cursor is already past the dword then) */
uint32_t CMemStream::ReadIndexSlot(uint32_t minValue, uint32_t maxValue)
{
    if ((uint32_t)(cursor - base) + 4 > size)
        Overflow();
    uint32_t v = *(uint32_t *)cursor;
    cursor += 4;
    if (v < minValue)
        Overflow();
    if (v > maxValue)
        Overflow();
    return v;
}

/* slot 3 (0x408340): a dword from the cursor that must equal expected; otherwise the original throws */
void CMemStream::ReadDwordExpectSlot(uint32_t expected)
{
    if ((uint32_t)(cursor - base) + 4 > size)
        Overflow();
    uint32_t v = *(uint32_t *)cursor;
    cursor += 4;
    if (v != expected)
        Overflow();
}

/* slot 4 (0x4083a0): the bytes go to the callback of the stream (fastcall, the count on the stack) */
void CMemStream::WriteBytesSlot(const void *src, uint32_t n)
{
    ((void (CC_FASTCALL *)(CMemStream *, const void *, uint32_t))cbBytes)(this, src, n);
}

/* slots 5 and 6 (0x4083c0, 0x4083d0): the dword goes to the callback of the stream */
void CMemStream::WriteDwordSlot(uint32_t v)
{
    ((void (CC_FASTCALL *)(CMemStream *, uint32_t))cbDword)(this, v);
}

/* 0x4083E0: the checksum of the buffer, continued from the seed (the original pushes the seed, size and base for Adler32) */
uint32_t CMemStream::Checksum(uint32_t seed)
{
    return util::Adler32(base, size, seed);
}

/* hook entry points: the original calling conventions; each calls its member */
void CC_THISCALL S4R_CMemStream_InitDefault(CMemStream *self) { self->InitDefault(); }
void CC_THISCALL S4R_CMemStream_InitWrap(CMemStream *self, uint8_t *buf, uint32_t bufSize) { self->InitWrap(buf, bufSize); }
void CC_THISCALL S4R_CMemStream_InitEmpty(CMemStream *self) { self->InitEmpty(); }
void CC_THISCALL S4R_CMemStream_InitOwned(CMemStream *self, bool wide) { self->InitOwned(wide); }
void CC_THISCALL S4R_CMemStream_Dtor(CMemStream *self) { self->Dtor(); }
void CC_THISCALL S4R_CMemStream_ResetBuffer(CMemStream *self) { self->ResetBuffer(); }
void CC_THISCALL S4R_CMemStream_AddSize(CMemStream *self, uint32_t n) { self->CountBytes(n); }
void CC_FASTCALL S4R_CMemStream_WriteBytes(CMemStream *self, const void *src, uint32_t n) { self->StoreBytes(src, n); }
void CC_THISCALL S4R_CMemStream_AddFour(CMemStream *self) { self->CountDword(); }
void CC_FASTCALL S4R_CMemStream_WriteDword(CMemStream *self, uint32_t v) { self->StoreDword(v); }
void CC_STDCALL S4R_CMemStream_Read(CMemStream *self, void *dst, uint32_t n) { self->ReadSlot(dst, n); }
uint32_t CC_STDCALL S4R_CMemStream_ReadIndex(CMemStream *self, uint32_t minValue, uint32_t maxValue) { return self->ReadIndexSlot(minValue, maxValue); }
uint32_t CC_STDCALL S4R_CMemStream_ReadDword(CMemStream *self) { return self->ReadDwordSlot(); }
void CC_STDCALL S4R_CMemStream_ReadDwordExpect(CMemStream *self, uint32_t expected) { self->ReadDwordExpectSlot(expected); }
void CC_STDCALL S4R_CMemStream_WriteBytesV(CMemStream *self, const void *src, uint32_t n) { self->WriteBytesSlot(src, n); }
void CC_STDCALL S4R_CMemStream_WriteDwordV(CMemStream *self, uint32_t v) { self->WriteDwordSlot(v); }
uint32_t CC_THISCALL S4R_CMemStream_Checksum(CMemStream *self, uint32_t seed)
{
    const uint32_t r = self->Checksum(seed);
    S4R_NO_TAIL_JUMP();
    return r;
}

}
}

/* hook entry points of the default callbacks: file scope, like the other hook thunks */
void CC_FASTCALL S4R_CMemStream_DiscardBytes(io::stream::CMemStream *self, const void *src, uint32_t n)
{
    io::stream::CMemStream::DiscardBytes(self, src, n);
    S4R_NO_TAIL_JUMP();
}

void CC_FASTCALL S4R_CMemStream_DiscardDword(io::stream::CMemStream *self, uint32_t v)
{
    io::stream::CMemStream::DiscardDword(self, v);
    S4R_NO_TAIL_JUMP();
}
