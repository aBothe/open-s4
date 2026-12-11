/* msvc6_stream.h - the MSVCP60 stream operators the game calls through its IAT, for any std::ostream / std::istream.
 *
 * The imports are the operators of the base classes (operator<< and operator>> of basic_ostream / basic_istream,
 * ostream::put, istream::read), so they work on every stream: the text save's file, the std::ostrstream of
 * io/stream/COStrStream.hpp, and the debug dump. OStream and IStream are the stream objects themselves: the object
 * is the `this` the import is called with, so a call reads like the stream's own method:
 *
 *   stream->OutUInt(1);          // ostream << unsigned
 *   stream->InInt(&value);       // istream >> int&
 *
 * Each method returns the stream, so calls chain as in the original. One method per import slot; the argument types
 * are the ones the original's call pushes: a short goes through the short slot, an unsigned short through the unsigned
 * one, a byte as a bool through OutBoolByte (the callee reads the low byte of the value as it is). Overloads are not
 * used: the slot is chosen by the name.
 *
 * The classes have no data: an OStream * or IStream * is the address of the MSVCP60 object.
 */
#ifndef S4R_MSVC6_STREAM_H
#define S4R_MSVC6_STREAM_H

#include "msvc6.h"

namespace msvc6 {

class OStream {
public:
    /* operator<<(ostream &, char): a free function (cdecl), the stream first */
    OStream *OutChar(char c)
    {
        return (OStream *)((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))(this, c);
    }

    /* member operator<< of ostream */
    OStream *OutUInt(unsigned v)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))(this, v);
    }

    OStream *OutBool(bool v)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))(this, v);
    }

    OStream *OutInt(int v)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))(this, v);
    }

    OStream *OutShort(short v)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, short))IAT_PTR(0x005C159C))(this, v);
    }

    OStream *OutUShort(unsigned v)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C15B0))(this, v);
    }

    /* operator<<(bool) with the value pushed as it is (a dword whose low byte is the bool) */
    OStream *OutBoolByte(uint32_t v)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, uint32_t))IAT_PTR(0x005C1574))(this, v);
    }

    /* ostream::put(char) */
    OStream *OutPut(char c)
    {
        return (OStream *)((void *(CC_THISCALL *)(void *, char))IAT_PTR(0x005C15B4))(this, c);
    }

    /* the separator of a field: a space */
    OStream *OutSpace()
    {
        return OutChar(' ');
    }
};

class IStream {
public:
    /* member operator>> of istream: the value's address */
    IStream *InUInt(unsigned *p)
    {
        return (IStream *)((void *(CC_THISCALL *)(void *, unsigned *))IAT_PTR(0x005C1584))(this, p);
    }

    /* the bool's address (the callee writes its byte) */
    IStream *InBool(void *p)
    {
        return (IStream *)((void *(CC_THISCALL *)(void *, void *))IAT_PTR(0x005C1554))(this, p);
    }

    IStream *InShort(short *p)
    {
        return (IStream *)((void *(CC_THISCALL *)(void *, short *))IAT_PTR(0x005C151C))(this, p);
    }

    IStream *InInt(int *p)
    {
        return (IStream *)((void *(CC_THISCALL *)(void *, int *))IAT_PTR(0x005C1588))(this, p);
    }

    IStream *InUShort(uint16_t *p)
    {
        return (IStream *)((void *(CC_THISCALL *)(void *, uint16_t *))IAT_PTR(0x005C1580))(this, p);
    }

    /* istream::read(char *, count) */
    IStream *InRead(char *p, int n)
    {
        return (IStream *)((void *(CC_THISCALL *)(void *, char *, int))IAT_PTR(0x005C1590))(this, p, n);
    }
};

}

#endif
