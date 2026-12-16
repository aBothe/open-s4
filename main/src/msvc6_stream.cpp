/* msvc6_stream.cpp - the out-of-line stream operators and methods of msvc6_stream.h: each one calls its MSVCP60 import
 * through the game's IAT (the slot is the address in the comment), with the arguments the original's call pushes. */
#include "msvc6_stream.h"

namespace msvc6 {

/* operator<<(ostream &, char): a free function (cdecl), the stream first */
OStream &operator<<(OStream &s, char c)
{
    return *(OStream *)((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))(&s, c);
}

/* member operator<< of ostream */
OStream &operator<<(OStream &s, unsigned v)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))(&s, v);
}

OStream &operator<<(OStream &s, bool v)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))(&s, v);
}

OStream &operator<<(OStream &s, int v)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))(&s, v);
}

OStream &operator<<(OStream &s, short v)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, short))IAT_PTR(0x005C159C))(&s, v);
}

OStream &operator<<(OStream &s, uint16_t v)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C15B0))(&s, v);
}

/* member operator>> of istream: the value's address */
IStream &operator>>(IStream &s, unsigned *p)
{
    return *(IStream *)((void *(CC_THISCALL *)(void *, unsigned *))IAT_PTR(0x005C1584))(&s, p);
}

IStream &operator>>(IStream &s, bool *p)
{
    return *(IStream *)((void *(CC_THISCALL *)(void *, bool *))IAT_PTR(0x005C1554))(&s, p);
}

IStream &operator>>(IStream &s, short *p)
{
    return *(IStream *)((void *(CC_THISCALL *)(void *, short *))IAT_PTR(0x005C151C))(&s, p);
}

IStream &operator>>(IStream &s, int *p)
{
    return *(IStream *)((void *(CC_THISCALL *)(void *, int *))IAT_PTR(0x005C1588))(&s, p);
}

IStream &operator>>(IStream &s, uint16_t *p)
{
    return *(IStream *)((void *(CC_THISCALL *)(void *, uint16_t *))IAT_PTR(0x005C1580))(&s, p);
}

/* the dword whose low byte is the bool, pushed as it is (operator<<(bool) with that argument) */
OStream &OStream::OutBoolByte(uint32_t v)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, uint32_t))IAT_PTR(0x005C1574))(this, v);
}

/* ostream::put(char) */
OStream &OStream::OutPut(char c)
{
    return *(OStream *)((void *(CC_THISCALL *)(void *, char))IAT_PTR(0x005C15B4))(this, c);
}

/* the separator of a field: a space */
OStream &OStream::OutSpace()
{
    return *this << (char)(' ');
}

/* 0x460900 (cdecl, ret 0): ' ', the float whose bits are given, ' '. The class of the float (_fpclass of its double, MSVCRT 0x5C178C)
   decides first: classes 1 and 2 (NaN), 4 (-inf) and 0x200 (+inf) are written as 0. The stream's ios part is found through the
   vbtable displacement at [vbptr + 4]; the field at +0x10 of it is saved, set to 0x12 for the float, and restored at the end. */
OStream &OStream::OutFloatBits(uint32_t bits)
{
    const double value = static_cast<double>(*reinterpret_cast<const float *>(&bits));
    const int fpclass = ((int(CC_CDECL *)(double))IAT_PTR(0x005C178C))(value);
    if (fpclass == 1 || fpclass == 2 || fpclass == 4 || fpclass == 0x200)
        bits = 0;

    const int displacement = reinterpret_cast<const int *>(*reinterpret_cast<void *const *>(this))[1];
    int32_t *field = reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + displacement + 0x10);
    const int32_t saved = *field;
    *field = 0x12;
    *this << ' ';
    ((void *(CC_THISCALL *)(void *, uint32_t))IAT_PTR(0x005C1420))(this, bits);
    *this << ' ';
    *field = saved;
    return *this;
}

/* istream::read(char *, count) */
IStream &IStream::InRead(char *p, int n)
{
    return *(IStream *)((void *(CC_THISCALL *)(void *, char *, int))IAT_PTR(0x005C1590))(this, p, n);
}

}

/* 0x460900 (cdecl, ret 0): the hook thunk of OStream::OutFloatBits */
void CC_CDECL S4R_OStream_OutFloatBits(msvc6::OStream *s, uint32_t bits)
{
    s->OutFloatBits(bits);
    S4R_NO_TAIL_JUMP();
}
