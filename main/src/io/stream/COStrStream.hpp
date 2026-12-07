/* io/stream/COStrStream.hpp - a std::ostrstream as the game's code uses it (MSVCP60, the imports of S4_Main).
 *
 * The object is 0x98 bytes on the caller's stack, laid out as the original's (checked in MSVCP60.DLL, the
 * game's own copy): the ostream part at +0, the strstreambuf at +4, the virtual base ios_base at +0x54 (the
 * vtable of the object holds that displacement at +4). Every call goes through the game's IAT, with the same
 * arguments as the original's code: the constructor takes four stack arguments (buffer, count, mode and the flag
 * 1 for the most-derived construction). The text is read back through the streambuf's put pointers (the
 * pointers stored at +0x14 and +0x24, and the buffer pointer at +0x20), as the original's pcount does.
 */
#ifndef S4R_COSTRSTREAM_HPP
#define S4R_COSTRSTREAM_HPP

#include "msvc6.h"

namespace io {
namespace stream {

class COStrStream {
public:
    alignas(8) uint8_t raw[0x98];

    uint32_t Construct(int count = 0x40000); /* the ostrstream constructor (buffer 0, the count, mode 2); returns the
                                        * exception mask it had before the writer set its own (6) */
    void  RestoreMask(uint32_t old);   /* the exception mask set back to old & 7, then the state checked again */
    void  Destroy();                   /* the destructors of the virtual base and the ios_base */
    void *InsertChar(char c);          /* ostream << char (free operator), returns the stream */
    void *InsertUint(void *stream, unsigned v); /* ostream << unsigned (member), returns the stream */
    void *InsertBool(void *stream, uint32_t v); /* ostream << bool (member; the value's low byte is the bool) */
    void *InsertInt(void *stream, int v);       /* ostream << int (member) */
    void *InsertUshort(void *stream, uint16_t v); /* ostream << unsigned short (member) */
    void  PutChar(char c);             /* ostream::put */
    void  Freeze(bool on);             /* strstreambuf::freeze, on the streambuf at +4 */
    unsigned PCount();                 /* pcount(): the written length (0 when nothing was written) */
    const char *Str();                 /* str(): the buffer (not frozen: call before Freeze(false)) */
    void *Stream() { return raw; }     /* the object as ostream& */
};

}
}

#endif
