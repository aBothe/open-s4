/**
 * @file CMemStream.cpp
 * @brief io::stream (class CMemStream, guessed name; the buffered memory stream of the save files, original vtable 0x5C1E90)
 * @details
 *   InitDefault (0x408100, the constructor), InitWrap (0x408140), InitEmpty (0x408170), InitOwned (0x4081A0), the destructor (0x408130 with
 *   0x4081E0), write helpers (0x408410, 0x408420, 0x408460, 0x408470), the virtual slots 0 (Read), 1 (ReadIndex, 0x4082C0: a dword in a range
 *   [min, max], else throw), 2 (ReadDword), 3 (ReadDwordExpect, 0x408340: a dword that must equal the argument, else throw), 4 (WriteBytes) and
 *   5 / 6 (WriteDword and WriteTag, through the callback at +0x18). The S4R_CMemStream_* functions at the end are the hook thunks with the
 *   original calling conventions. The overflow path calls the original growth (0x404200) and throw (0x5B0280) with the same exception info,
 *   so it is not checked. Tested: a save made with the rebuilt stream (streamtest.exe, 414468 bytes) loads back in the rebuilt game without
 *   a crash; the original-code load was run but the original writes no load log lines, so the comparison of the two loads is not done. Save
 *   files differ between runs by timing, so no byte comparison. The save writers (0x4E5C50, 0x4E5CD0 and the others) are still original.
 */

/*
 * CMemStream.cpp - the buffered memory stream of the save files; see CMemStream.hpp.
 */
#include "s4.h"
#include "io/FileCommon.hpp"
#include "CS4InvalidMapException.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "io/stream/CMemStream.hpp"
#include "util/Adler32.hpp"

using io::stream::CMemStream;

namespace io {
namespace stream {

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

/* 0x408100 (the constructor): the fields of a stream with nothing in it; the vtable pointer is set by the compiler */
void CMemStream::InitDefault()
{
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
    mode = 2;
    size = 0;
    base = 0;
    cursor = 0;
    cbBytes = (void *)S4R_CMemStream_AddSize;   /* 0x408410 */
    cbDword = (void *)S4R_CMemStream_AddFour;   /* 0x408460 */
}

/* 0x4081a0: a stream that owns its buffer (the size is the mode: 3, or 4 when wide); the size is read, not set */
void CMemStream::InitOwned(bool wide)
{
    mode = wide ? 4 : 3;
    base = (uint8_t *)LIB_NEW(size);
    cursor = base;
    cbBytes = (void *)S4R_CMemStream_WriteBytes; /* 0x408420 */
    cbDword = (void *)S4R_CMemStream_WriteDword; /* 0x408470 */
}

/* 0x4081E0 (thiscall, no arguments; ret 0): the owned buffer is freed when its mode is 4, then the fields are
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
void CC_STDCALL CMemStream::Read(void *dst, uint32_t n)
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
uint32_t CC_STDCALL CMemStream::ReadDword()
{
    if ((uint32_t)(cursor - base) + 4 > size)
        Overflow();
    uint32_t v = *(uint32_t *)cursor;
    cursor += 4;
    return v;
}

/* slot 1 (0x4082c0): a dword from the cursor that must lie in [minValue, maxValue]; otherwise the original
 * throws (the cursor is already past the dword then) */
uint32_t CC_STDCALL CMemStream::ReadIndex(uint32_t minValue, uint32_t maxValue)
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
void CC_STDCALL CMemStream::ReadDwordExpect(uint32_t expected)
{
    if ((uint32_t)(cursor - base) + 4 > size)
        Overflow();
    uint32_t v = *(uint32_t *)cursor;
    cursor += 4;
    if (v != expected)
        Overflow();
}

/* slot 4 (0x4083a0): the bytes go to the callback of the stream (fastcall, the count on the stack) */
void CC_STDCALL CMemStream::WriteBytes(const void *src, uint32_t n)
{
    ((void (CC_FASTCALL *)(CMemStream *, const void *, uint32_t))cbBytes)(this, src, n);
}

/* slot 5 (0x4083c0): the dword goes to the callback of the stream */
void CC_STDCALL CMemStream::WriteDword(uint32_t v)
{
    ((void (CC_FASTCALL *)(CMemStream *, uint32_t))cbDword)(this, v);
}

/* slot 6 (0x4083d0): the tag goes to the same callback as a dword */
void CC_STDCALL CMemStream::WriteTag(uint32_t tag)
{
    ((void (CC_FASTCALL *)(CMemStream *, uint32_t))cbDword)(this, tag);
}

/* 0x4083E0: the checksum of the buffer, continued from the seed (the original pushes the seed, size and base for Adler32) */
uint32_t CMemStream::Checksum(uint32_t seed)
{
    return util::Adler32(base, size, seed);
}

/* hook entry points: the original calling conventions; each calls its member */

/* 0x408100 (thiscall; returns this in eax, as the original's first instruction leaves it): builds the object in place */
CMemStream *CC_THISCALL S4R_CMemStream_InitDefault(CMemStream *self)
{
    ::new (static_cast<void *>(self)) CMemStream();
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x408140 (thiscall, three stack arguments in effect; returns this): the object was built by InitDefault */
CMemStream *CC_THISCALL S4R_CMemStream_InitWrap(CMemStream *self, uint8_t *buf, uint32_t bufSize)
{
    self->InitWrap(buf, bufSize);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x408170 (thiscall; eax is 0 at its ret) */
uint32_t CC_THISCALL S4R_CMemStream_InitEmpty(CMemStream *self)
{
    self->InitEmpty();
    S4R_NO_TAIL_JUMP();
    return 0;
}

/* 0x4081A0 (thiscall, one stack argument: wide; ret 4; eax is the owned buffer at its ret) */
uint8_t *CC_THISCALL S4R_CMemStream_InitOwned(CMemStream *self, bool wide)
{
    self->InitOwned(wide);
    S4R_NO_TAIL_JUMP();
    return self->base;
}

/* 0x408130 (thiscall, ret 0): the destructor; the vtable pointer is not reset (the object is dead after it) */
void CC_THISCALL S4R_CMemStream_Dtor(CMemStream *self)
{
    self->~CMemStream();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CMemStream_ResetBuffer(CMemStream *self) { self->ResetBuffer(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CMemStream_AddSize(CMemStream *self, uint32_t n) { self->CountBytes(n); S4R_NO_TAIL_JUMP(); }
void CC_FASTCALL S4R_CMemStream_WriteBytes(CMemStream *self, const void *src, uint32_t n) { self->StoreBytes(src, n); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CMemStream_AddFour(CMemStream *self) { self->CountDword(); S4R_NO_TAIL_JUMP(); }
void CC_FASTCALL S4R_CMemStream_WriteDword(CMemStream *self, uint32_t v) { self->StoreDword(v); S4R_NO_TAIL_JUMP(); }
void CC_STDCALL S4R_CMemStream_Read(CMemStream *self, void *dst, uint32_t n) { self->Read(dst, n); S4R_NO_TAIL_JUMP(); }
uint32_t CC_STDCALL S4R_CMemStream_ReadIndex(CMemStream *self, uint32_t minValue, uint32_t maxValue)
{
    const uint32_t r = self->ReadIndex(minValue, maxValue);
    S4R_NO_TAIL_JUMP();
    return r;
}
uint32_t CC_STDCALL S4R_CMemStream_ReadDword(CMemStream *self)
{
    const uint32_t r = self->ReadDword();
    S4R_NO_TAIL_JUMP();
    return r;
}
void CC_STDCALL S4R_CMemStream_ReadDwordExpect(CMemStream *self, uint32_t expected) { self->ReadDwordExpect(expected); S4R_NO_TAIL_JUMP(); }
void CC_STDCALL S4R_CMemStream_WriteBytesV(CMemStream *self, const void *src, uint32_t n) { self->WriteBytes(src, n); S4R_NO_TAIL_JUMP(); }
void CC_STDCALL S4R_CMemStream_WriteDwordV(CMemStream *self, uint32_t v) { self->WriteDword(v); S4R_NO_TAIL_JUMP(); }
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
