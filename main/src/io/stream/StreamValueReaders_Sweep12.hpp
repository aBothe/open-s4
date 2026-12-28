/* io/stream/StreamValueReaders_Sweep12.hpp - the scalar readers of a text stream, one function per MSVCP60 operator>> slot
 * (sweep 12). Each reads one value with the operator of its type, then fails the way the original does when the stream has
 * failbit or badbit set: the (de)-serialisation exception (0x5C1F8C with the throw info 0x60C8F8). Implementation:
 * io/stream/StreamValueReaders_Sweep12.cpp.
 *
 * The original reuses the argument slot of the stream pointer as the destination of the value, so a value that is not stored
 * keeps the low byte of that pointer. The readers that return a byte (ReadShortLowByte, ReadEscapedByte, ReadBoolByte) keep it. */
#ifndef S4R_IO_STREAM_STREAMVALUEREADERS_SWEEP12_HPP
#define S4R_IO_STREAM_STREAMVALUEREADERS_SWEEP12_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

namespace io {
namespace stream {

/* 0x408A50: operator>>(short &), returns the low byte of the value (al) */
uint8_t ReadShortLowByte(msvc6::IStream &stream);
/* 0x408A90: operator>>(unsigned short &), returns the value (ax) */
uint16_t ReadUnsignedShort(msvc6::IStream &stream);
/* 0x408AD0: operator>>(unsigned int &), returns the value (eax) */
uint32_t ReadUnsignedInt(msvc6::IStream &stream);
/* 0x408B50: operator>>(short &), returns the value (ax) */
int16_t ReadSignedShort(msvc6::IStream &stream);
/* 0x408B90: operator>>(int &), returns the value (eax) */
int32_t ReadSignedInt(msvc6::IStream &stream);
/* 0x408C10: operator>>(double &), returns the value in st(0) */
double ReadDouble(msvc6::IStream &stream);
/* 0x408C60: skips blanks, reads a token one byte at a time up to a space (istream::read), then atof (MSVCRT) on it; the value is in
 * st(0). The original has no length check: a token of 255 bytes or more overruns the 256-byte buffer (bug of the original kept). */
double ReadTokenAsDouble(msvc6::IStream &stream);
/* 0x408CF0: one escaped character through io::stream::ReadEscapedChar (0x40BC30), returns it (al) */
uint8_t ReadEscapedByte(msvc6::IStream &stream);
/* 0x408E20: operator>>(bool &), returns the byte (al) */
uint8_t ReadBoolByte(msvc6::IStream &stream);

/* hook thunks (cdecl, one argument: the stream; plain ret). The twin 0x408B10 has the same body as 0x408A50. */
uint8_t CC_CDECL S4R_ReadShortLowByte(msvc6::IStream *stream);          /* 0x408A50 */
uint8_t CC_CDECL S4R_ReadShortLowByteTwin(msvc6::IStream *stream);      /* 0x408B10 */
uint16_t CC_CDECL S4R_ReadUnsignedShort(msvc6::IStream *stream);        /* 0x408A90 */
uint32_t CC_CDECL S4R_ReadUnsignedInt(msvc6::IStream *stream);          /* 0x408AD0 */
int16_t CC_CDECL S4R_ReadSignedShort(msvc6::IStream *stream);           /* 0x408B50 */
int32_t CC_CDECL S4R_ReadSignedInt(msvc6::IStream *stream);             /* 0x408B90 */
double CC_CDECL S4R_ReadDouble(msvc6::IStream *stream);                 /* 0x408C10 */
double CC_CDECL S4R_ReadTokenAsDouble(msvc6::IStream *stream);          /* 0x408C60 */
uint8_t CC_CDECL S4R_ReadEscapedByte(msvc6::IStream *stream);           /* 0x408CF0 */
uint8_t CC_CDECL S4R_ReadBoolByte(msvc6::IStream *stream);              /* 0x408E20 */

}
}

#endif
