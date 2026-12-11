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
 * The methods are defined out of line in msvc6_stream.cpp: each import is called from one place.
 *
 * The classes have no data: an OStream * or IStream * is the address of the MSVCP60 object.
 */
#ifndef S4R_MSVC6_STREAM_H
#define S4R_MSVC6_STREAM_H

#include "msvc6.h"

namespace msvc6 {

class OStream {
public:
    OStream *OutChar(char c);        /* operator<<(ostream &, char): a free function (cdecl), the stream first */
    OStream *OutUInt(unsigned v);    /* member operator<< of ostream */
    OStream *OutBool(bool v);
    OStream *OutInt(int v);
    OStream *OutShort(short v);
    OStream *OutUShort(unsigned v);
    OStream *OutBoolByte(uint32_t v); /* operator<<(bool) with the value pushed as it is (a dword whose low byte is the bool) */
    OStream *OutPut(char c);         /* ostream::put(char) */
    OStream *OutSpace();             /* the separator of a field: a space */
};

class IStream {
public:
    IStream *InUInt(unsigned *p);    /* member operator>> of istream: the value's address */
    IStream *InBool(void *p);        /* the bool's address (the callee writes its byte) */
    IStream *InShort(short *p);
    IStream *InInt(int *p);
    IStream *InUShort(uint16_t *p);
    IStream *InRead(char *p, int n); /* istream::read(char *, count) */
};

}

#endif
