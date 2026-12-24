/* msvc6_stream.cpp - the out-of-line stream operators and methods of msvc6_stream.h: each one calls its MSVCP60 import
 * through the game's IAT (the slot is the address in the comment), with the arguments the original's call pushes. */
#include "msvc6_stream.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"

namespace msvc6 {

/* operator<<(ostream &, char): a free function (cdecl), the stream first */
OStream &operator<<(OStream &s, char c)
{
    return *(OStream *)msvcp_ostream_put_char(&s, c);
}

/* member operator<< of ostream */
OStream &operator<<(OStream &s, unsigned v)
{
    return *(OStream *)msvcp_ostream_put_uint(&s, v);
}

OStream &operator<<(OStream &s, bool v)
{
    return *(OStream *)msvcp_ostream_put_bool(&s, v);
}

OStream &operator<<(OStream &s, int v)
{
    return *(OStream *)msvcp_ostream_put_int(&s, v);
}

OStream &operator<<(OStream &s, short v)
{
    return *(OStream *)msvcp_ostream_put_short(&s, v);
}

OStream &operator<<(OStream &s, uint16_t v)
{
    return *(OStream *)msvcp_ostream_put_ushort(&s, v);
}

/* member operator>> of istream: the value's address */
IStream &operator>>(IStream &s, unsigned *p)
{
    return *(IStream *)msvcp_istream_get_uint(&s, p);
}

IStream &operator>>(IStream &s, unsigned long *p)
{
    return *(IStream *)msvcp_istream_get_ulong(&s, reinterpret_cast<uint32_t *>(p));
}

IStream &operator>>(IStream &s, bool *p)
{
    return *(IStream *)msvcp_istream_get_bool(&s, p);
}

IStream &operator>>(IStream &s, short *p)
{
    return *(IStream *)msvcp_istream_get_short(&s, p);
}

IStream &operator>>(IStream &s, int *p)
{
    return *(IStream *)msvcp_istream_get_int(&s, p);
}

IStream &operator>>(IStream &s, uint16_t *p)
{
    return *(IStream *)msvcp_istream_get_ushort(&s, p);
}

/* the dword whose low byte is the bool, pushed as it is (operator<<(bool) with that argument) */
OStream &OStream::OutBoolByte(uint32_t v)
{
    return *(OStream *)msvcp_ostream_put_bool(this, v);
}

/* ostream::put(char) */
OStream &OStream::OutPut(char c)
{
    return *(OStream *)msvcp_ostream_put(this, c);
}

/* 0x460900 (cdecl, ret 0): ' ', the float whose bits are given, ' '. The class of the float (_fpclass of its double, MSVCRT 0x5C178C)
   decides first: classes 1 and 2 (NaN), 4 (-inf) and 0x200 (+inf) are written as 0. The stream's ios part is found through the
   vbtable displacement at [vbptr + 4]; the field at +0x10 of it is saved, set to 0x12 for the float, and restored at the end. */
OStream &OStream::OutFloatBits(uint32_t bits)
{
    const double value = static_cast<double>(*reinterpret_cast<const float *>(&bits));
    const int fpclass = crt_fpclass(value);
    if (fpclass == 1 || fpclass == 2 || fpclass == 4 || fpclass == 0x200)
        bits = 0;

    const int displacement = reinterpret_cast<const int *>(*reinterpret_cast<void *const *>(this))[1];
    int32_t *field = reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + displacement + 0x10);
    const int32_t saved = *field;
    *field = 0x12;
    *this << ' ';
    msvcp_ostream_put_float(this, bits);
    *this << ' ';
    *field = saved;
    return *this;
}

/* istream::read(char *, count) */
IStream &IStream::InRead(char *p, int n)
{
    return *(IStream *)msvcp_istream_read(this, p, n);
}

}

/* 0x460900 (cdecl, ret 0): the hook thunk of OStream::OutFloatBits */
void CC_CDECL S4R_OStream_OutFloatBits(msvc6::OStream *s, uint32_t bits)
{
    s->OutFloatBits(bits);
    S4R_NO_TAIL_JUMP();
}
