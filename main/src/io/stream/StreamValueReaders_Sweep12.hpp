/* io/stream/StreamValueReaders_Sweep12.hpp - the scalar readers of a text stream, one function per MSVCP60 operator>> slot
 * (sweep 12). Each reads one value with the operator of its type, then fails the way the original does when the stream has
 * failbit or badbit set: the (de)-serialisation exception (SerialError, throw info 0x60C8F8). Implementation:
 * io/stream/StreamValueReaders_Sweep12.cpp.
 *
 * The original reuses the argument slot of the stream pointer as the destination of the value, so a value that is not stored
 * keeps the low byte of that pointer. The readers that return a byte (ReadShortLowByte, ReadEscapedByte, ReadBoolByte) keep it. */
#ifndef S4R_IO_STREAM_STREAMVALUEREADERS_SWEEP12_HPP
#define S4R_IO_STREAM_STREAMVALUEREADERS_SWEEP12_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"

namespace io {
namespace stream {

/* 0x408A50: operator>>(short &), returns the low byte of the value (al) */
uint8_t ReadShortLowByte(io::stream::TextReader &stream);
/* 0x408A90: operator>>(unsigned short &), returns the value (ax) */
uint16_t ReadUnsignedShort(io::stream::TextReader &stream);
/* 0x408AD0: operator>>(unsigned int &), returns the value (eax) */
uint32_t ReadUnsignedInt(io::stream::TextReader &stream);
/* 0x408B50: operator>>(short &), returns the value (ax) */
int16_t ReadSignedShort(io::stream::TextReader &stream);
/* 0x408B90: operator>>(int &), returns the value (eax) */
int32_t ReadSignedInt(io::stream::TextReader &stream);
/* 0x408C60: skips blanks, reads a token one byte at a time up to a space (istream::read), then atof (MSVCRT) on it; the value is in
 * st(0). The original has no length check: a token of 255 bytes or more overruns the 256-byte buffer (bug of the original kept). */
double ReadTokenAsDouble(io::stream::TextReader &stream);
/* 0x408CF0: one escaped character through io::stream::ReadEscapedChar (0x40BC30), returns it (al) */
uint8_t ReadEscapedByte(io::stream::TextReader &stream);
/* 0x408E20: operator>>(bool &), returns the byte (al) */
uint8_t ReadBoolByte(io::stream::TextReader &stream);

/* hook thunks (cdecl, one argument: the stream; plain ret). The twin 0x408B10 has the same body as 0x408A50. */
uint8_t CC_CDECL S4R_ReadShortLowByte(io::stream::TextReader *stream);          /* 0x408A50 */
uint8_t CC_CDECL S4R_ReadShortLowByteTwin(io::stream::TextReader *stream);      /* 0x408B10 */
uint16_t CC_CDECL S4R_ReadUnsignedShort(io::stream::TextReader *stream);        /* 0x408A90 */
uint32_t CC_CDECL S4R_ReadUnsignedInt(io::stream::TextReader *stream);          /* 0x408AD0 */
int16_t CC_CDECL S4R_ReadSignedShort(io::stream::TextReader *stream);           /* 0x408B50 */
int32_t CC_CDECL S4R_ReadSignedInt(io::stream::TextReader *stream);             /* 0x408B90 */
double CC_CDECL S4R_ReadTokenAsDouble(io::stream::TextReader *stream);          /* 0x408C60 */
uint8_t CC_CDECL S4R_ReadEscapedByte(io::stream::TextReader *stream);           /* 0x408CF0 */
uint8_t CC_CDECL S4R_ReadBoolByte(io::stream::TextReader *stream);              /* 0x408E20 */

}
}

#endif
