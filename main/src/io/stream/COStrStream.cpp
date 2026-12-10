/*
 * COStrStream.cpp - the std::ostrstream wrapper of io/stream/COStrStream.hpp. Every call is the import the
 * original calls, with the same arguments (the import slots are in S4_Main's IAT: MSVCP60.dll).
 */
#include "s4.h"
#include "io/stream/COStrStream.hpp"

using io::stream::COStrStream;

namespace io {
namespace stream {

/* the imports: their IAT slots hold the functions (the slot of the basic_ios vtable holds its address) */
#define IAT_ostrstream_ctor   ((void (CC_THISCALL *)(void *, void *, int, int, int))IAT_PTR(0x005C15C4))
#define IAT_ios_clear         ((void (CC_THISCALL *)(void *, int, bool))IAT_PTR(0x005C15A0))
#define IAT_insert_char       ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))   /* operator<<(ostream&, char) */
#define IAT_insert_uint       ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))
#define IAT_insert_bool       ((void *(CC_THISCALL *)(void *, uint32_t))IAT_PTR(0x005C1574)) /* operator<<(bool) */
#define IAT_insert_int        ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C)) /* operator<<(int) */
#define IAT_insert_ushort     ((void *(CC_THISCALL *)(void *, uint16_t))IAT_PTR(0x005C15B0)) /* operator<<(unsigned short) */
#define IAT_put_char          ((void *(CC_THISCALL *)(void *, char))IAT_PTR(0x005C15B4))
#define IAT_freeze            ((void (CC_THISCALL *)(void *, bool))IAT_PTR(0x005C15AC))
#define IAT_ostrstream_dtor   ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C15A8))
#define IAT_ios_base_dtor     ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1598))
#define IAT_basic_ios_vtable  ((void *)IAT_PTR(0x005C15B8))

#define OFF_VBASE_STATE       0x08  /* the state word (exceptions) of the ios_base at disp + 8 */
#define OFF_STREAMBUF         0x04  /* the strstreambuf */
#define OFF_BUF_PTR           0x20  /* holds the address of the buffer pointer */
#define OFF_PNEXT_PTR         0x24  /* holds the address of the put pointer (pptr) */
#define OFF_PBASE_PTR         0x14  /* holds the address of the put base (pbase) */

/* the displacement of the ios_base: the vtable of the object holds it at +4 */
static int VBaseDisp(void *obj)
{
    return ((int *)*(void **)obj)[1];
}

uint32_t COStrStream::Construct(int count)
{
    /* the flag 1 is the most-derived construction (the vtables are set) */
    IAT_ostrstream_ctor(raw, 0, count, 2, 1);
    int disp = VBaseDisp(raw);
    uint32_t old = *(uint32_t *)(raw + disp + OFF_VBASE_STATE);
    *(uint32_t *)(raw + disp + OFF_VBASE_STATE) = 6; /* exceptions(badbit | failbit) */
    int state = *(int *)(raw + disp + 4);
    IAT_ios_clear(raw + disp, state, false);
    return old;
}

void COStrStream::RestoreMask(uint32_t old)
{
    int disp = VBaseDisp(raw);
    *(uint32_t *)(raw + disp + OFF_VBASE_STATE) = old & 7;
    int state = *(int *)(raw + disp + 4);
    IAT_ios_clear(raw + disp, state, false);
}

void COStrStream::Destroy()
{
    /* the original destroys through the ios_base's address (obj + disp), then the ios_base itself */
    int disp = VBaseDisp(raw);
    IAT_ostrstream_dtor(raw + disp);
    *(void **)(raw + disp) = IAT_basic_ios_vtable;
    IAT_ios_base_dtor(raw + disp);
}

void *COStrStream::InsertChar(char c)
{
    return IAT_insert_char(raw, c);
}

void *COStrStream::InsertUint(void *stream, unsigned v)
{
    return IAT_insert_uint(stream, v);
}

void *COStrStream::InsertBool(void *stream, uint32_t v)
{
    return IAT_insert_bool(stream, v);
}

void *COStrStream::InsertInt(void *stream, int v)
{
    return IAT_insert_int(stream, v);
}

void *COStrStream::InsertUshort(void *stream, uint16_t v)
{
    return IAT_insert_ushort(stream, v);
}

void COStrStream::PutChar(char c)
{
    IAT_put_char(raw, c);
}

void COStrStream::Freeze(bool on)
{
    IAT_freeze(raw + OFF_STREAMBUF, on);
}

/* the length of the text: the put pointer minus the put base, both read through the addresses stored in the
 * object (0 when there is no put pointer) */
unsigned COStrStream::PCount()
{
    uint32_t pnext = **(uint32_t **)(raw + OFF_PNEXT_PTR);
    if (pnext == 0)
        return 0;
    uint32_t pbase = **(uint32_t **)(raw + OFF_PBASE_PTR);
    return pnext - pbase;
}

const char *COStrStream::Str()
{
    return *(const char **)*(void **)(raw + OFF_BUF_PTR);
}

}
}
