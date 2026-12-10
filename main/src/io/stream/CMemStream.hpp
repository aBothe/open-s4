/* io/stream/CMemStream.hpp - the buffered memory stream of the save files (vtable 0x5C1E90). The class name is a guess
 * (no RTTI under this name). Layout: vtable, mode (+4: 1 wraps a buffer, 2 has none, 3 / 4 own a buffer; 4 is freed by
 * the destructor), size (+8), base (+0xC), cursor (+0x10), callbacks (+0x14 for bytes, +0x18 for dwords).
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
};

/* constructors and destructor (thiscall) */
void CC_THISCALL S4R_CMemStream_InitDefault(io::stream::CMemStream *self);                 /* 0x408100 */
void CC_THISCALL S4R_CMemStream_InitWrap(io::stream::CMemStream *self, uint8_t *buf, uint32_t size); /* 0x408140 */
void CC_THISCALL S4R_CMemStream_InitEmpty(io::stream::CMemStream *self);                   /* 0x408170 */
void CC_THISCALL S4R_CMemStream_InitOwned(io::stream::CMemStream *self, bool wide);        /* 0x4081A0 */
void CC_THISCALL S4R_CMemStream_Dtor(io::stream::CMemStream *self);                        /* 0x408130 */

/* helpers (0x408410, 0x408420, 0x408460, 0x408470) */
void CC_THISCALL S4R_CMemStream_AddSize(io::stream::CMemStream *self, uint32_t n);
void CC_FASTCALL S4R_CMemStream_WriteBytes(io::stream::CMemStream *self, const void *src, uint32_t n);
void CC_THISCALL S4R_CMemStream_AddFour(io::stream::CMemStream *self);
void CC_FASTCALL S4R_CMemStream_WriteDword(io::stream::CMemStream *self, uint32_t v);

/* virtual slots (stdcall, the object as the first argument) */
void CC_STDCALL S4R_CMemStream_Read(io::stream::CMemStream *self, void *dst, uint32_t n);    /* slot 0, 0x408220 */
uint32_t CC_STDCALL S4R_CMemStream_ReadIndex(io::stream::CMemStream *self, uint32_t minValue, uint32_t maxValue); /* slot 1, 0x4082C0 */
uint32_t CC_STDCALL S4R_CMemStream_ReadDword(io::stream::CMemStream *self);                /* slot 2, 0x408280 */
void CC_STDCALL S4R_CMemStream_ReadDwordExpect(io::stream::CMemStream *self, uint32_t expected); /* slot 3, 0x408340 */
void CC_STDCALL S4R_CMemStream_WriteBytesV(io::stream::CMemStream *self, const void *src, uint32_t n); /* slot 4 */
void CC_STDCALL S4R_CMemStream_WriteDwordV(io::stream::CMemStream *self, uint32_t v);      /* slots 5 and 6 */

}
}

#endif