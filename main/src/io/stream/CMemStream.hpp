/* io/stream/CMemStream.hpp - the buffered memory stream of the save files (vtable 0x5C1E90). The class name is a guess
 * (no RTTI under this name). Layout: vtable, mode (+4: 1 wraps a buffer, 2 has none, 3 / 4 own a buffer; 4 is freed by
 * the destructor), size (+8), base (+0xC), cursor (+0x10), callbacks (+0x14 for bytes, +0x18 for dwords).
 * The vtable (stdcall, the stream as the first argument):
 *   slot 0 (+0x00) read bytes             -> Read(dst, n)
 *   slot 1 (+0x04) read a dword in a range -> ReadIndex(min, max), returns the dword, throws outside [min, max]
 *   slot 2 (+0x08) read a dword           -> ReadDword(), operator>>
 *   slot 3 (+0x0C) read a given dword     -> ReadDwordExpect(tag), throws on any other value
 *   slot 4 (+0x10) write bytes            -> WriteBytes(src, n)
 *   slot 5 (+0x14) write a dword          -> WriteDword(value), operator<<
 *   slot 6 (+0x18) write a tag            -> WriteTag(tag)
 * Code that reads or writes a stream uses these members and operators: they dispatch through vptr, as the original
 * callers do. The *Slot members are what the slots run, Store* / Count* are the callbacks behind the two write slots,
 * and the S4R_CMemStream_* functions at the end are the hook entry points (thunks in CMemStream.cpp).
 * All virtual slots are rebuilt. */
#ifndef S4R_CMEMSTREAM_HPP
#define S4R_CMEMSTREAM_HPP

#include "msvc6.h"

namespace io {
namespace stream {

class CMemStream {
public:
    void *vptr;            /* +0x00: 0x5C1E90 */
    uint32_t mode;         /* +0x04 */
    uint32_t size;         /* +0x08 */
    uint8_t *base;         /* +0x0C */
    uint8_t *cursor;       /* +0x10 */
    void *cbBytes;         /* +0x14 */
    void *cbDword;         /* +0x18 */

    /* constructors and destructor */
    void InitDefault();                          /* 0x408100 */
    void InitWrap(uint8_t *buf, uint32_t bufSize); /* 0x408140: a stream over an existing buffer */
    void InitEmpty();                            /* 0x408170: a stream without a buffer */
    void InitOwned(bool wide);                   /* 0x4081A0: owns its buffer (mode 3, or 4 when wide) */
    void Dtor();                                 /* 0x408130: sets the vtable, then ResetBuffer */
    void ResetBuffer();                          /* 0x4081E0 (thiscall, no arguments; ret 0): frees the owned buffer when mode is 4 and zeroes the fields */

    /* reading and writing: calls through the vtable */
    void Read(void *dst, uint32_t n)
    {
        ((void (CC_STDCALL *)(CMemStream *, void *, uint32_t))VFUNC(this, 0))(this, dst, n);
    }
    uint32_t ReadIndex(uint32_t minValue, uint32_t maxValue)
    {
        return ((uint32_t (CC_STDCALL *)(CMemStream *, uint32_t, uint32_t))VFUNC(this, 1))(this, minValue, maxValue);
    }
    uint32_t ReadDword()
    {
        return ((uint32_t (CC_STDCALL *)(CMemStream *))VFUNC(this, 2))(this);
    }
    void ReadDwordExpect(uint32_t expected)
    {
        ((void (CC_STDCALL *)(CMemStream *, uint32_t))VFUNC(this, 3))(this, expected);
    }
    void WriteBytes(const void *src, uint32_t n)
    {
        ((void (CC_STDCALL *)(CMemStream *, const void *, uint32_t))VFUNC(this, 4))(this, src, n);
    }
    void WriteDword(uint32_t v)
    {
        ((void (CC_STDCALL *)(CMemStream *, uint32_t))VFUNC(this, 5))(this, v);
    }
    void WriteTag(uint32_t tag)
    {
        ((void (CC_STDCALL *)(CMemStream *, uint32_t))VFUNC(this, 6))(this, tag);
    }
    CMemStream &operator>>(uint32_t &v)
    {
        v = ReadDword();
        return *this;
    }
    CMemStream &operator<<(uint32_t v)
    {
        WriteDword(v);
        return *this;
    }

    /* what the slots run */
    void ReadSlot(void *dst, uint32_t n);                         /* slot 0, 0x408220 */
    uint32_t ReadIndexSlot(uint32_t minValue, uint32_t maxValue); /* slot 1, 0x4082C0 */
    uint32_t ReadDwordSlot();                                     /* slot 2, 0x408280 */
    void ReadDwordExpectSlot(uint32_t expected);                  /* slot 3, 0x408340 */
    void WriteBytesSlot(const void *src, uint32_t n);             /* slot 4, 0x4083A0: through the callback at +0x14 */
    void WriteDwordSlot(uint32_t v);                              /* slots 5 and 6, 0x4083C0 / 0x4083D0: through the callback at +0x18 */

    /* 0x4083E0 (thiscall, one argument: the seed; ret 4): the Adler-32 of the buffer (base, size) continued from seed
       (util::Adler32, 0x58A740). Not a vtable slot; the caller is CAIScripting (0x50FFD0, slot 3). */
    uint32_t Checksum(uint32_t seed);

    /* the callbacks of the streams without a buffer (Count*) or with an owned one (Store*) */
    void CountBytes(uint32_t n);                  /* 0x408410: the size grows by n */
    void StoreBytes(const void *src, uint32_t n); /* 0x408420: writes n bytes from src at the cursor */
    void CountDword();                            /* 0x408460: the size grows by four */
    void StoreDword(uint32_t v);                  /* 0x408470: writes a dword at the cursor */

    /* the default callbacks of a stream that has no sink (InitDefault, InitWrap, Dtor): they do nothing.
       0x408400: fastcall (this in ecx, the bytes in edx, the count on the stack; ret 4). */
    static void CC_FASTCALL DiscardBytes(CMemStream *self, const void *src, uint32_t n);
    /* 0x408450: fastcall (this in ecx, the dword in edx; plain ret) */
    static void CC_FASTCALL DiscardDword(CMemStream *self, uint32_t v);
};

}
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(io::stream::CMemStream, mode) == 0x04, "CMemStream layout");
static_assert(offsetof(io::stream::CMemStream, size) == 0x08, "CMemStream layout");
static_assert(offsetof(io::stream::CMemStream, base) == 0x0C, "CMemStream layout");
static_assert(offsetof(io::stream::CMemStream, cursor) == 0x10, "CMemStream layout");
static_assert(offsetof(io::stream::CMemStream, cbBytes) == 0x14, "CMemStream layout");
static_assert(offsetof(io::stream::CMemStream, cbDword) == 0x18, "CMemStream layout");
#pragma clang diagnostic pop

/* hook entry points (CMemStream.cpp): the original calling conventions, each calls its member */
namespace io {
namespace stream {
void CC_THISCALL S4R_CMemStream_InitDefault(io::stream::CMemStream *self);                 /* 0x408100 */
void CC_THISCALL S4R_CMemStream_InitWrap(io::stream::CMemStream *self, uint8_t *buf, uint32_t bufSize); /* 0x408140 */
void CC_THISCALL S4R_CMemStream_InitEmpty(io::stream::CMemStream *self);                   /* 0x408170 */
void CC_THISCALL S4R_CMemStream_InitOwned(io::stream::CMemStream *self, bool wide);        /* 0x4081A0 */
void CC_THISCALL S4R_CMemStream_Dtor(io::stream::CMemStream *self);                        /* 0x408130 */
void CC_THISCALL S4R_CMemStream_ResetBuffer(io::stream::CMemStream *self);                 /* 0x4081E0 (ret 0) */
void CC_THISCALL S4R_CMemStream_AddSize(io::stream::CMemStream *self, uint32_t n);         /* 0x408410 */
void CC_FASTCALL S4R_CMemStream_WriteBytes(io::stream::CMemStream *self, const void *src, uint32_t n); /* 0x408420 */
void CC_THISCALL S4R_CMemStream_AddFour(io::stream::CMemStream *self);                     /* 0x408460 */
void CC_FASTCALL S4R_CMemStream_WriteDword(io::stream::CMemStream *self, uint32_t v);      /* 0x408470 */
void CC_STDCALL S4R_CMemStream_Read(io::stream::CMemStream *self, void *dst, uint32_t n);  /* slot 0, 0x408220 */
uint32_t CC_STDCALL S4R_CMemStream_ReadIndex(io::stream::CMemStream *self, uint32_t minValue, uint32_t maxValue); /* slot 1, 0x4082C0 */
uint32_t CC_STDCALL S4R_CMemStream_ReadDword(io::stream::CMemStream *self);              /* slot 2, 0x408280 */
void CC_STDCALL S4R_CMemStream_ReadDwordExpect(io::stream::CMemStream *self, uint32_t expected); /* slot 3, 0x408340 */
void CC_STDCALL S4R_CMemStream_WriteBytesV(io::stream::CMemStream *self, const void *src, uint32_t n); /* slot 4 */
void CC_STDCALL S4R_CMemStream_WriteDwordV(io::stream::CMemStream *self, uint32_t v);    /* slots 5 and 6 */
uint32_t CC_THISCALL S4R_CMemStream_Checksum(io::stream::CMemStream *self, uint32_t seed); /* 0x4083E0 */
}
}

/* hook entry points of the default callbacks (file scope, defined in CMemStream.cpp) */
void CC_FASTCALL S4R_CMemStream_DiscardBytes(io::stream::CMemStream *self, const void *src, uint32_t n); /* 0x408400 */
void CC_FASTCALL S4R_CMemStream_DiscardDword(io::stream::CMemStream *self, uint32_t v);                 /* 0x408450 */

#endif
