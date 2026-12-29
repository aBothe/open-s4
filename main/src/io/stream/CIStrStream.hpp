/* io/stream/CIStrStream.hpp - a std::istrstream as the settler loader builds it (MSVCP60, the imports of S4_Main; the
 * vbtable of the istrstream is S4_Main's own, the virtual base gets the class CIStrStreamIos): the istream part at +0, the strstreambuf at +8, the virtual base
 * ios_base at +0x58. The values are read with msvc6::IStream (msvc6_stream.h). The exception mask is badbit | failbit
 * while the object lives. */
#ifndef S4R_CISTRSTREAM_HPP
#define S4R_CISTRSTREAM_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

namespace io {
namespace stream {

class CIStrStream {
public:
    alignas(8) uint8_t raw[0xA0];

    uint32_t Construct(const char *text); /* istrstream(text, 0); returns the exception mask it had */
    void  RestoreMask(uint32_t old);   /* the exception mask set back to old & 7, then the state checked again */
    void  Destroy();
    msvc6::IStream &Stream() { return *reinterpret_cast<msvc6::IStream *>(raw); }
};

}
}

#endif
