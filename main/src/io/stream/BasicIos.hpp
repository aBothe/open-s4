/* io/stream/BasicIos.hpp - the part of the MSVCP60 basic_ios that the stream readers of this folder use. It is found at the
 * ios_base of an istream (the virtual base: its displacement is in the vbtable, see CIStrStream.hpp). The offsets are those
 * the listings of 0x40BC30 and 0x40BD60 use: the vtable word, the iostate at +4 (goodbit 0, eofbit 1, failbit 2, badbit 4),
 * the exceptions() mask at +8, the flags() at +0xC (skipws is bit 0, 0x7FFF is the format mask) and the rdbuf() pointer at +0x28. */
#ifndef S4R_IO_STREAM_BASICIOS_HPP
#define S4R_IO_STREAM_BASICIOS_HPP

#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "msvc6_stream.h"

namespace io {
namespace stream {

struct BasicIos {
    const void *vftable;              /* +0x00 */
    int         state;                /* +0x04: the iostate */
    uint32_t    exceptMask;           /* +0x08: exceptions() */
    uint32_t    fmtFlags;             /* +0x0C: flags(); bit 0 is skipws */
    uint8_t     reserved10[0x18];     /* +0x10 */
    void       *rdbuf;                /* +0x28: rdbuf() */

    /* the ios_base of the istream stream: the displacement of the virtual base is the second word of the vbtable */
    static BasicIos &Of(msvc6::IStream &stream);
    /* clear(state | failbit | (rdbuf() ? 0 : badbit), false): the failure the readers set */
    void SetFailure();
};

static_assert(sizeof(BasicIos) == 0x2C, "basic_ios part: rdbuf is the last member");
static_assert(offsetof(BasicIos, state) == 0x04, "iostate");
static_assert(offsetof(BasicIos, exceptMask) == 0x08, "exceptions()");
static_assert(offsetof(BasicIos, fmtFlags) == 0x0C, "flags()");
static_assert(offsetof(BasicIos, rdbuf) == 0x28, "rdbuf()");

inline BasicIos &BasicIos::Of(msvc6::IStream &stream)
{
    uint8_t *raw = reinterpret_cast<uint8_t *>(&stream);
    const int32_t *vbtable = *reinterpret_cast<const int32_t *const *>(raw);
    return *reinterpret_cast<BasicIos *>(raw + vbtable[1]);
}

inline void BasicIos::SetFailure()
{
    int bits = state | 2;
    if (rdbuf == nullptr)
        bits |= 4;
    msvcp_ios_base_clear(this, bits, false);
}

}
}

#endif
