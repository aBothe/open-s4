/* io/stream/CMemStream.hpp - the buffered memory stream of the save files (the original's vtable 0x5C1E90; a C++ class with its own
 * vtable now). The class name is a guess (no RTTI under this name). Layout: vtable pointer (+0), mode (+4: 1 wraps a buffer, 2 has
 * none, 3 / 4 own a buffer; 4 is freed by the destructor), size (+8), base (+0xC), cursor (+0x10), callbacks (+0x14 for bytes,
 * +0x18 for dwords).
 * The virtuals, in the original's slot order. They are stdcall (the stream is the first stack argument), so the original code that
 * still calls the slots keeps its convention:
 *   slot 0 (+0x00) Read             read bytes
 *   slot 1 (+0x04) ReadIndex        read a dword in a range, throws outside [min, max]
 *   slot 2 (+0x08) ReadDword        read a dword (operator>>)
 *   slot 3 (+0x0C) ReadDwordExpect  read a dword that must equal the argument, throws otherwise
 *   slot 4 (+0x10) WriteBytes       write bytes through the callback at +0x14
 *   slot 5 (+0x14) WriteDword       write a dword through the callback at +0x18 (operator<<)
 *   slot 6 (+0x18) WriteTag         write a tag through the callback at +0x18
 * The original has no destructor slot, so the destructor is not virtual. The vtable pointer is set by the constructor only; the
 * hook 0x408100 builds the object with placement new. The init routines (InitWrap, InitEmpty, InitOwned) set the fields only. */
#ifndef S4R_CMEMSTREAM_HPP
#define S4R_CMEMSTREAM_HPP

#include "msvc6.h"

namespace io {
namespace stream {

class CMemStream final {
public:
    CMemStream() { InitDefault(); }
    ~CMemStream() { ResetBuffer(); }

    /* the virtual slots (in this order) */
    virtual void CC_STDCALL Read(void *dst, uint32_t n);
    virtual uint32_t CC_STDCALL ReadIndex(uint32_t minValue, uint32_t maxValue);
    virtual uint32_t CC_STDCALL ReadDword();
    virtual void CC_STDCALL ReadDwordExpect(uint32_t expected);
    virtual void CC_STDCALL WriteBytes(const void *src, uint32_t n);
    virtual void CC_STDCALL WriteDword(uint32_t v);
    virtual void CC_STDCALL WriteTag(uint32_t tag);

    /* the field setters of the original's init routines (the vtable pointer is not touched) */
    void InitDefault();                            /* 0x408100: the fields of a stream with nothing in it */
    void InitWrap(uint8_t *buf, uint32_t bufSize); /* 0x408140: a stream over an existing buffer */
    void InitEmpty();                              /* 0x408170: a stream without a buffer */
    void InitOwned(bool wide);                     /* 0x4081A0: owns its buffer (mode 3, or 4 when wide); reads size */
    void ResetBuffer();                            /* 0x4081E0 (thiscall, no arguments; ret 0): frees the owned buffer when mode is 4 and zeroes the fields */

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

    /* 0x4083E0 (thiscall, one argument: the seed; ret 4): the Adler-32 of the buffer (base, size) continued from seed
       (util::Adler32, 0x58A740). Not a vtable slot; the caller is CAIScripting (0x50FFD0, slot 3). */
    uint32_t Checksum(uint32_t seed);

    /* the callbacks of the streams without a buffer (Count*) or with an owned one (Store*) */
    void CountBytes(uint32_t n);                  /* 0x408410: the size grows by n */
    void StoreBytes(const void *src, uint32_t n); /* 0x408420: writes n bytes from src at the cursor */
    void CountDword();                            /* 0x408460: the size grows by four */
    void StoreDword(uint32_t v);                  /* 0x408470: writes a dword at the cursor */

    /* the default callbacks of a stream that has no sink (InitDefault, InitWrap): they do nothing.
       0x408400: fastcall (this in ecx, the bytes in edx, the count on the stack; ret 4). */
    static void CC_FASTCALL DiscardBytes(CMemStream *self, const void *src, uint32_t n);
    /* 0x408450: fastcall (this in ecx, the dword in edx; plain ret) */
    static void CC_FASTCALL DiscardDword(CMemStream *self, uint32_t v);

    uint32_t mode;    /* +0x04 */
    uint32_t size;    /* +0x08 */
    uint8_t *base;    /* +0x0C */
    uint8_t *cursor;  /* +0x10 */
    void *cbBytes;    /* +0x14 */
    void *cbDword;    /* +0x18 */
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
static_assert(sizeof(io::stream::CMemStream) == 0x1C, "CMemStream size");

/* hook entry points (CMemStream.cpp): the original calling conventions, each calls its member */
namespace io {
namespace stream {
io::stream::CMemStream *CC_THISCALL S4R_CMemStream_InitDefault(io::stream::CMemStream *self);                 /* 0x408100 (returns this) */
io::stream::CMemStream *CC_THISCALL S4R_CMemStream_InitWrap(io::stream::CMemStream *self, uint8_t *buf, uint32_t bufSize); /* 0x408140 (returns this) */
uint32_t CC_THISCALL S4R_CMemStream_InitEmpty(io::stream::CMemStream *self);                   /* 0x408170 (returns 0) */
uint8_t *CC_THISCALL S4R_CMemStream_InitOwned(io::stream::CMemStream *self, bool wide);        /* 0x4081A0 (returns base) */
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
void CC_STDCALL S4R_CMemStream_WriteBytesV(io::stream::CMemStream *self, const void *src, uint32_t n); /* slot 4, 0x4083A0 */
void CC_STDCALL S4R_CMemStream_WriteDwordV(io::stream::CMemStream *self, uint32_t v);    /* slots 5 and 6, 0x4083C0 / 0x4083D0 */
uint32_t CC_THISCALL S4R_CMemStream_Checksum(io::stream::CMemStream *self, uint32_t seed); /* 0x4083E0 */
}
}

/* hook entry points of the default callbacks (file scope, defined in CMemStream.cpp) */
void CC_FASTCALL S4R_CMemStream_DiscardBytes(io::stream::CMemStream *self, const void *src, uint32_t n); /* 0x408400 */
void CC_FASTCALL S4R_CMemStream_DiscardDword(io::stream::CMemStream *self, uint32_t v);                 /* 0x408450 */

#endif
