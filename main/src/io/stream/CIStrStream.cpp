/*
 * CIStrStream.cpp - the std::istrstream wrapper of io/stream/CIStrStream.hpp. The calls and their order are those the
 * original's settler loader (0x454DD0) inlines. The strstreambuf constructor 0x455060 is io::stream::StrStreamBuf.
 */
#include "io/stream/StrStreamBuf.hpp"
#include "s4.h"
#include "io/stream/CIStrStream.hpp"
#include "io/stream/CIStrStreamIos.hpp"
#include "msvc6_msvcp.h"

namespace io {
namespace stream {

namespace {

constexpr int OFF_STREAMBUF = 0x08; /* the strstreambuf */
constexpr int OFF_VBASE     = 0x58; /* the ios_base of the most derived object */

CIStrStreamIos &VBase(uint8_t *raw)
{
    const int32_t *vbtable = *reinterpret_cast<const int32_t **>(raw);
    return *reinterpret_cast<CIStrStreamIos *>(raw + vbtable[1]);
}

void SetVtable(void *object, uint32_t vftable)
{
    *static_cast<uint32_t *>(object) = vftable;
}

/* the vbtable of std::istrstream (the exe's at 0x5C91A4): no vbptr offset, the virtual base at OFF_VBASE */
const int32_t ISTRSTREAM_VBTABLE[2] = {0, OFF_VBASE};

}

uint32_t CIStrStream::Construct(const char *text)
{
    SetVtable(raw, reinterpret_cast<uint32_t>(ISTRSTREAM_VBTABLE));
    msvcp_ios_base_ctor(raw + OFF_VBASE);
    *reinterpret_cast<void **>(raw + OFF_VBASE) = msvcp_basic_ios_vftable;
    msvcp_istream_ctor(raw, raw + OFF_STREAMBUF, false, 0);
    StrStreamBuf::Construct(raw + OFF_STREAMBUF, text, 0);
    ::new (static_cast<void *>(&VBase(raw))) CIStrStreamIos; /* the stream's own vptr for the virtual base */
    CIStrStreamIos &ios = VBase(raw);
    const uint32_t old = ios.exceptMask;
    ios.exceptMask = 6; /* exceptions(badbit | failbit) */
    msvcp_ios_base_clear(&ios, ios.state, false);
    return old;
}

void CIStrStream::RestoreMask(uint32_t old)
{
    CIStrStreamIos &ios = VBase(raw);
    ios.exceptMask = old & 7;
    msvcp_ios_base_clear(&ios, ios.state, false);
}

void CIStrStream::Destroy()
{
    CIStrStreamIos &ios = VBase(raw);
    msvcp_istrstream_dtor(&ios);
    *reinterpret_cast<void **>(&ios) = msvcp_basic_ios_vftable;
    msvcp_ios_base_dtor(&ios);
}

}
}
