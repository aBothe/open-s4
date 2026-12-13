/**
 * @file CMemStream.cpp
 * @brief io::stream (class CMemStream, guessed name; the buffered memory stream of the save files, vtable 0x5C1E90)
 * @details
 *   constructors (0x408100, 0x408140, 0x408170, 0x4081A0), destructor (0x408130 with 0x4081E0), write helpers (0x408410, 0x408420, 0x408460, 0x408470), virtual slots 0 (Read), 1 (ReadIndex, 0x4082C0: a dword in a range [min, max], else throw), 2 (ReadDword), 3 (ReadDwordExpect, 0x408340: a dword that must equal the argument, else throw), 4 and 5/6 (writes through the callbacks at +0x14 and +0x18). All virtual slots are rebuilt. The overflow path calls the original growth (0x404200) and throw (0x5B0280) with the same exception info, so it is not checked. Tested: a save made with the rebuilt stream (streamtest.exe, 414468 bytes) loads back in the rebuilt game without a crash; the original-code load was run but the original writes no load log lines, so the comparison of the two loads is not done. Save files differ between runs by timing, so no byte comparison. The save writers (0x4E5C50, 0x4E5CD0 and the others) are still original.
 */

/*
 * CMemStream.cpp - the buffered memory stream of the save files; see CMemStream.hpp.
 */
#include "s4.h"
#include "io/stream/CMemStream.hpp"

using io::stream::CMemStream;

static_assert(__builtin_offsetof(io::stream::CMemStream, mode) == 0x04, "stream layout");
static_assert(__builtin_offsetof(io::stream::CMemStream, size) == 0x08, "stream layout");
static_assert(__builtin_offsetof(io::stream::CMemStream, base) == 0x0C, "stream layout");
static_assert(__builtin_offsetof(io::stream::CMemStream, cursor) == 0x10, "stream layout");
static_assert(__builtin_offsetof(io::stream::CMemStream, cbBytes) == 0x14, "stream layout");
static_assert(__builtin_offsetof(io::stream::CMemStream, cbDword) == 0x18, "stream layout");

namespace io {
namespace stream {

#define STREAM_VTABLE ((void *)0x005C1E90)
#define STREAM_DEFAULT_BYTES ((void *)0x00408400)
#define STREAM_DEFAULT_DWORD ((void *)0x00408450)
#define ORIG_STREAM_GROW   ((void (CC_THISCALL *)(void *))0x00404200)
#define ORIG_STREAM_THROW  ((void (CC_CDECL *)(void *, const void *))0x005B0280)
#define STREAM_EXC_INFO    ((const void *)0x0060C650)
#define LIB_FREE           ((void (CC_CDECL *)(void *))0x005AFEF6)
#define LIB_NEW            ((void *(CC_CDECL *)(size_t))0x005B0242)

/* the overflow path of the original: the exception object is built by 0x404200 and thrown through 0x5b0280 */
static __attribute__((noinline)) void Overflow()
{
    unsigned char ex[0x100];
    ORIG_STREAM_GROW(ex);
    ORIG_STREAM_THROW(ex, STREAM_EXC_INFO);
}

/* 0x408100 */
void CC_THISCALL S4R_CMemStream_InitDefault(CMemStream *self)
{
    self->vptr = STREAM_VTABLE;
    self->mode = 0;
    self->size = 0;
    self->base = 0;
    self->cursor = 0;
    self->cbBytes = STREAM_DEFAULT_BYTES;
    self->cbDword = STREAM_DEFAULT_DWORD;
}

/* 0x408140: a stream over an existing buffer */
void CC_THISCALL S4R_CMemStream_InitWrap(CMemStream *self, uint8_t *buf, uint32_t size)
{
    self->vptr = STREAM_VTABLE;
    self->mode = 1;
    self->size = size;
    self->base = buf;
    self->cursor = buf;
    self->cbBytes = STREAM_DEFAULT_BYTES;
    self->cbDword = STREAM_DEFAULT_DWORD;
}

/* 0x408170: a stream without a buffer */
void CC_THISCALL S4R_CMemStream_InitEmpty(CMemStream *self)
{
    self->vptr = STREAM_VTABLE;
    self->mode = 2;
    self->size = 0;
    self->base = 0;
    self->cursor = 0;
    self->cbBytes = (void *)S4R_CMemStream_AddSize;   /* 0x408410 */
    self->cbDword = (void *)S4R_CMemStream_AddFour;   /* 0x408460 */
}

/* 0x4081a0: a stream that owns its buffer (the size is the mode: 3, or 4 when wide) */
void CC_THISCALL S4R_CMemStream_InitOwned(CMemStream *self, bool wide)
{
    self->vptr = STREAM_VTABLE;
    self->mode = wide ? 4 : 3;
    self->base = (uint8_t *)LIB_NEW(self->size);
    self->cursor = self->base;
    self->cbBytes = (void *)S4R_CMemStream_WriteBytes; /* 0x408420 */
    self->cbDword = (void *)S4R_CMemStream_WriteDword; /* 0x408470 */
}

/* 0x408130 + 0x4081e0: the owned buffer is freed when its mode is 4 */
void CC_THISCALL S4R_CMemStream_Dtor(CMemStream *self)
{
    self->vptr = STREAM_VTABLE;
    if (self->mode == 4 && self->base)
        LIB_FREE(self->base);
    self->mode = 0;
    self->size = 0;
    self->base = 0;
    self->cursor = 0;
    self->cbBytes = STREAM_DEFAULT_BYTES;
    self->cbDword = STREAM_DEFAULT_DWORD;
}

/* 0x408410: the size grows by n */
void CC_THISCALL S4R_CMemStream_AddSize(CMemStream *self, uint32_t n)
{
    self->size += n;
}

/* 0x408420: writes n bytes from src at the cursor */
void CC_FASTCALL S4R_CMemStream_WriteBytes(CMemStream *self, const void *src, uint32_t n)
{
    unsigned char *dst = self->cursor;
    const unsigned char *s = (const unsigned char *)src;
    for (uint32_t i = 0; i < n; i++)
        dst[i] = s[i];
    self->cursor += n;
}

/* 0x408460: the size grows by four */
void CC_THISCALL S4R_CMemStream_AddFour(CMemStream *self)
{
    self->size += 4;
}

/* 0x408470: writes a dword at the cursor */
void CC_FASTCALL S4R_CMemStream_WriteDword(CMemStream *self, uint32_t v)
{
    *(uint32_t *)self->cursor = v;
    self->cursor += 4;
}

/* slot 0 (0x408220): copies n bytes from the cursor to dst; overflow of the size throws */
void CC_STDCALL S4R_CMemStream_Read(CMemStream *self, void *dst, uint32_t n)
{
    if ((uint32_t)(self->cursor - self->base) + n > self->size)
        Overflow();
    unsigned char *s = self->cursor;
    unsigned char *d = (unsigned char *)dst;
    for (uint32_t i = 0; i < n; i++)
        d[i] = s[i];
    self->cursor += n;
}

/* slot 2 (0x408280): a dword from the cursor */
uint32_t CC_STDCALL S4R_CMemStream_ReadDword(CMemStream *self)
{
    if ((uint32_t)(self->cursor - self->base) + 4 > self->size)
        Overflow();
    uint32_t v = *(uint32_t *)self->cursor;
    self->cursor += 4;
    return v;
}

/* slot 1 (0x4082c0): a dword from the cursor that must lie in [minValue, maxValue]; otherwise the original
 * throws (the cursor is already past the dword then) */
uint32_t CC_STDCALL S4R_CMemStream_ReadIndex(CMemStream *self, uint32_t minValue, uint32_t maxValue)
{
    if ((uint32_t)(self->cursor - self->base) + 4 > self->size)
        Overflow();
    uint32_t v = *(uint32_t *)self->cursor;
    self->cursor += 4;
    if (v < minValue)
        Overflow();
    if (v > maxValue)
        Overflow();
    return v;
}

/* slot 3 (0x408340): a dword from the cursor that must equal expected; otherwise the original throws */
void CC_STDCALL S4R_CMemStream_ReadDwordExpect(CMemStream *self, uint32_t expected)
{
    if ((uint32_t)(self->cursor - self->base) + 4 > self->size)
        Overflow();
    uint32_t v = *(uint32_t *)self->cursor;
    self->cursor += 4;
    if (v != expected)
        Overflow();
}

/* slot 4 (0x4083a0): the bytes go to the callback of the stream (fastcall, the count on the stack) */
void CC_STDCALL S4R_CMemStream_WriteBytesV(CMemStream *self, const void *src, uint32_t n)
{
    ((void (CC_FASTCALL *)(CMemStream *, const void *, uint32_t))self->cbBytes)(self, src, n);
}

/* slots 5 and 6 (0x4083c0, 0x4083d0): the dword goes to the callback of the stream */
void CC_STDCALL S4R_CMemStream_WriteDwordV(CMemStream *self, uint32_t v)
{
    ((void (CC_FASTCALL *)(CMemStream *, uint32_t))self->cbDword)(self, v);
}

}
}