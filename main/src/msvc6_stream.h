/**
 * @file msvc6_stream.h
 * @brief -
 * @details
 *   the MSVCP60 stream operators the game calls through its IAT, for any ostream / istream (the text save, the ostrstream, the debug dump): one function per import slot (`msvc6::OutChar`, `OutUInt`, `OutBool`, `OutInt`, `OutShort`, `OutUShort`, `OutBoolByte`, `OutPut`, and the readers `InUInt`, `InBool`, `InShort`, `InInt`, `InUShort`), and `OutSpace`, the field separator. The stream is a `void *`, each call returns it
 */

/* msvc6_stream.h - the MSVCP60 stream operators the game calls through its IAT, for any std::ostream / std::istream.
 *
 * The imports are the operators of the base classes (operator<< and operator>> of basic_ostream / basic_istream),
 * so they work on every stream: the text save's file, the std::ostrstream of io/stream/COStrStream.hpp, and the debug
 * dump. OStream and IStream are the stream objects themselves, passed by reference as ostream &stream, so the
 * operators read as the C++ ones:
 *
 *   stream << 1u << ' ';        // operator<<(ostream &, unsigned), operator<<(ostream &, char)
 *   stream >> &value;           // operator>>(istream &, int &)
 *
 * Each operator returns the stream, so a chain works as in the original. One overload per import slot. An overload
 * is chosen by the type of its argument, so the call sites cast the value to the overload's type, as the original's
 * macros did: stream << (unsigned)(v). The guards below make any other integer type a compile error instead of a
 * silent choice of slot (uint8_t would promote to int).
 *
 * Not operators: OutBoolByte (a dword whose low byte is the bool, pushed as it is), OutPut (ostream::put), OutSpace
 * (a space) and InRead (istream::read takes a buffer and a count). The methods are defined out of line in
 * msvc6_stream.cpp: each import is called from one place.
 */
#ifndef S4R_MSVC6_STREAM_H
#define S4R_MSVC6_STREAM_H

#include "msvc6.h"

namespace msvc6 {

class OStream;
class IStream;

/* operator<<(ostream &, T): one overload per import slot */
OStream &operator<<(OStream &s, char c);
OStream &operator<<(OStream &s, unsigned v);
OStream &operator<<(OStream &s, bool v);
OStream &operator<<(OStream &s, int v);
OStream &operator<<(OStream &s, short v);
OStream &operator<<(OStream &s, uint16_t v);

/* any other type is an error: the slot must be chosen by a cast */
template <class T> OStream &operator<<(OStream &s, T v) = delete;

/* operator>>(istream &, T &): the address of the value */
IStream &operator>>(IStream &s, unsigned *p);
IStream &operator>>(IStream &s, bool *p);
IStream &operator>>(IStream &s, short *p);
IStream &operator>>(IStream &s, int *p);
IStream &operator>>(IStream &s, uint16_t *p);

template <class T> IStream &operator>>(IStream &s, T *p) = delete;

class OStream {
public:
    OStream &OutBoolByte(uint32_t v); /* operator<<(bool) with the value pushed as it is (its low byte is the bool) */
    OStream &OutPut(char c);          /* ostream::put(char) */
    OStream &OutSpace();              /* the separator of a field: a space */
    /* 0x460900 (cdecl, the stream and the float's bits; ret 0): ' ', the float with the bits pushed as they are, ' '. NaN and the infinities
       (_fpclass 1, 2, 4, 0x200) are written as 0. While the float is written, the field at +0x10 of the ios part is 0x12, then restored. */
    OStream &OutFloatBits(uint32_t bits);
};

class IStream {
public:
    IStream &InRead(char *p, int n);  /* istream::read(char *, count) */
};

}

/* 0x460900 (cdecl): the hook thunk of OStream::OutFloatBits */
void CC_CDECL S4R_OStream_OutFloatBits(msvc6::OStream *s, uint32_t bits);

#endif
