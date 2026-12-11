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
OStream *OStream::OutBoolByte(uint32_t v)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, uint32_t))IAT_PTR(0x005C1574))(this, v);
}

/* ostream::put(char) */
OStream *OStream::OutPut(char c)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, char))IAT_PTR(0x005C15B4))(this, c);
}

/* the separator of a field: a space */
OStream *OStream::OutSpace()
{
    return &(*this << (char)(' '));
}

/* istream::read(char *, count) */
IStream *IStream::InRead(char *p, int n)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, char *, int))IAT_PTR(0x005C1590))(this, p, n);
}

}
