/* io/stream/CIStringStream.hpp - a std::istringstream as the savegame loaders build it (MSVCP60, the imports of S4_Main):
 * the istream part at +0, the stringbuf at +8, the virtual base ios_base at +0x54 (the vbtable of MSVCP60 holds that
 * displacement). The original inlines the constructor, so the parts are constructed one by one. The values are read with
 * msvc6::IStream (msvc6_stream.h): s.Stream() >> &value. The exception mask is badbit | failbit while the object lives. */
#ifndef S4R_CISTRINGSTREAM_HPP
#define S4R_CISTRINGSTREAM_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

namespace io {
namespace stream {

class CIStringStream {
public:
    alignas(8) uint8_t raw[0x98];

    uint32_t Construct(const msvc6::MsvcString &text); /* istringstream(text, in); returns the exception mask it had */
    void  RestoreMask(uint32_t old);   /* the exception mask set back to old & 7, then the state checked again */
    void  Destroy();
    /* the inlined istream::tellg() as a stream offset: -1 when the stream has failed, else the buffer's read position */
    long  TellGet();
    void  SeekGet(long offset);        /* the inlined istream::seekg(streampos(offset)) */
    msvc6::IStream &Stream() { return *reinterpret_cast<msvc6::IStream *>(raw); }
};

}
}

#endif
