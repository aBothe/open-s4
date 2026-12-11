/* msvc6_stream.cpp - the out-of-line stream methods of msvc6_stream.h: each one calls its MSVCP60 import through the
 * game's IAT (the slot is the address in the comment), with the arguments the original's call pushes. */
#include "msvc6_stream.h"

namespace msvc6 {

/* operator<<(ostream &, char): a free function (cdecl), the stream first */
OStream *OStream::OutChar(char c)
{
    return (OStream *)((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))(this, c);
}

/* member operator<< of ostream */
OStream *OStream::OutUInt(unsigned v)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))(this, v);
}

OStream *OStream::OutBool(bool v)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))(this, v);
}

OStream *OStream::OutInt(int v)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))(this, v);
}

OStream *OStream::OutShort(short v)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, short))IAT_PTR(0x005C159C))(this, v);
}

OStream *OStream::OutUShort(unsigned v)
{
    return (OStream *)((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C15B0))(this, v);
}

/* operator<<(bool) with the value pushed as it is (a dword whose low byte is the bool) */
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
    return OutChar(' ');
}

/* member operator>> of istream: the value's address */
IStream *IStream::InUInt(unsigned *p)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, unsigned *))IAT_PTR(0x005C1584))(this, p);
}

/* the bool's address (the callee writes its byte) */
IStream *IStream::InBool(void *p)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, void *))IAT_PTR(0x005C1554))(this, p);
}

IStream *IStream::InShort(short *p)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, short *))IAT_PTR(0x005C151C))(this, p);
}

IStream *IStream::InInt(int *p)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, int *))IAT_PTR(0x005C1588))(this, p);
}

IStream *IStream::InUShort(uint16_t *p)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, uint16_t *))IAT_PTR(0x005C1580))(this, p);
}

/* istream::read(char *, count) */
IStream *IStream::InRead(char *p, int n)
{
    return (IStream *)((void *(CC_THISCALL *)(void *, char *, int))IAT_PTR(0x005C1590))(this, p, n);
}

}
