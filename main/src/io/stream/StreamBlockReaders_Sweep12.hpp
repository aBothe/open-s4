/* io/stream/StreamBlockReaders_Sweep12.hpp - three readers of a buffer or a quoted string (sweep 12), all cdecl with plain ret.
 * Implementation: io/stream/StreamBlockReaders_Sweep12.cpp.
 *   0x408480: a CMemStream over (buffer, size) is given to the object's virtual slot 0; the stream is released afterwards.
 *   0x4084F0: the object's slot 1 is called twice on a CMemStream: first without a buffer (it counts), then with an owned
 *   buffer (it stores). The buffer's base and size are written out, base first.
 *   0x408D40: a quoted string read through io::stream::ReadQuotedString into a temporary, then copied into the result. */
#ifndef S4R_IO_STREAM_STREAMBLOCKREADERS_SWEEP12_HPP
#define S4R_IO_STREAM_STREAMBLOCKREADERS_SWEEP12_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "msvc6_string.h"

namespace io {
namespace stream {

/* the object is a reader with a stdcall virtual slot 0 (this, CMemStream *); the names of the object's class are not known */
void ReadThroughMemStream(void *reader, uint8_t *buffer, uint32_t bufferSize);

/* the object's virtual slot 1 (this, CMemStream *) runs first without a buffer, then after the owned buffer is made; the result
 * is the buffer's base and its size */
void ReadCountedBlock(void *reader, uint8_t **outData, uint32_t *outSize);

/* the quoted string of the stream, copied into result; the result is returned (hidden out pointer in the original's frame) */
msvc6::MsvcString *ReadQuotedStringValue(msvc6::MsvcString *result, io::stream::TextReader *stream);

/* hook thunks (cdecl, plain ret) */
void CC_CDECL S4R_ReadThroughMemStream(void *reader, uint8_t *buffer, uint32_t bufferSize); /* 0x408480 */
void CC_CDECL S4R_ReadCountedBlock(void *reader, uint8_t **outData, uint32_t *outSize);    /* 0x4084F0 */
msvc6::MsvcString *CC_CDECL S4R_ReadQuotedStringValue(msvc6::MsvcString *result, io::stream::TextReader *stream); /* 0x408D40 */

}
}

#endif
