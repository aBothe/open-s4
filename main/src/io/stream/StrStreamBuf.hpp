/* io/stream/StrStreamBuf.hpp - std::strstreambuf over a constant text, whose constructor (0x455060) and vtable (0x5C91B0) the
 * exe emits. MSVCP60 exports the methods, not the vtable, so the DLL builds its own. */
#ifndef S4R_IO_STREAM_STRSTREAMBUF_HPP
#define S4R_IO_STREAM_STRSTREAMBUF_HPP

#include "msvc6.h"

namespace io::stream {

class StrStreamBuf {
public:
    /* strstreambuf(const char *text, int count) in place: the streambuf base with its copy of the global locale, then
     * strstreambuf::_Init as a constant buffer */
    static void Construct(void *self, const char *text, int count);
};

} // namespace io::stream

#endif
