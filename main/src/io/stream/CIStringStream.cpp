/*
 * CIStringStream.cpp - the std::istringstream wrapper of io/stream/CIStringStream.hpp. The calls and their order are those
 * the original's loaders (0x415050, 0x41AF30) inline.
 */
#include "s4.h"
#include "io/stream/CIStringStream.hpp"
#include "io/stream/StreamPosition.hpp"
#include "msvc6_msvcp.h"

namespace io {
namespace stream {

namespace {

constexpr int OFF_STRINGBUF = 0x08; /* the basic_stringbuf */
constexpr int OFF_VBASE     = 0x54; /* the ios_base of the most derived object */

/* the fields of the ios_base: its vtable, the state, the exception mask */
struct IosBase {
    const void *vftable;
    int         state;
    uint32_t    exceptMask;
};

IosBase &VBase(uint8_t *raw)
{
    const int32_t *vbtable = *reinterpret_cast<const int32_t **>(raw);
    return *reinterpret_cast<IosBase *>(raw + vbtable[1]);
}

void SetVtable(void *object, const void *vftable)
{
    *static_cast<const void **>(object) = vftable;
}

}

uint32_t CIStringStream::Construct(const msvc6::MsvcString &text)
{
    SetVtable(raw, msvcp_istringstream_vbtable);
    msvcp_ios_base_ctor(raw + OFF_VBASE);
    SetVtable(raw + OFF_VBASE, msvcp_basic_ios_vftable);
    msvcp_istream_ctor(raw, raw + OFF_STRINGBUF, false, 0);
    msvcp_stringbuf_ctor(raw + OFF_STRINGBUF, &text, 1); /* openmode in */
    IosBase &ios = VBase(raw);
    SetVtable(&ios, msvcp_istringstream_vftable);
    const uint32_t old = ios.exceptMask;
    ios.exceptMask = 6; /* exceptions(badbit | failbit) */
    msvcp_ios_base_clear(&ios, ios.state, false);
    return old;
}

void CIStringStream::RestoreMask(uint32_t old)
{
    IosBase &ios = VBase(raw);
    ios.exceptMask = old & 7;
    msvcp_ios_base_clear(&ios, ios.state, false);
}

long CIStringStream::TellGet()
{
    StreamPosition position;
    if (VBase(raw).state & 6) {
        position = StreamPosition::At(-1);
    } else {
        /* rdbuf() is the stringbuf of this object */
        msvcp_streambuf_pubseekoff(raw + OFF_STRINGBUF, &position, 0, 1 /* cur */, 1 /* in */);
    }
    return position.Offset();
}

void CIStringStream::SeekGet(long offset)
{
    msvcp_istream_seekg(raw, StreamPosition::At(offset));
}

void CIStringStream::Destroy()
{
    SetVtable(&VBase(raw), msvcp_istringstream_vftable);
    SetVtable(raw + OFF_STRINGBUF, msvcp_stringbuf_vftable);
    msvcp_stringbuf_tidy(raw + OFF_STRINGBUF);
    msvcp_streambuf_dtor(raw + OFF_STRINGBUF);
    SetVtable(&VBase(raw), msvcp_istream_vftable);
    SetVtable(raw + OFF_VBASE, msvcp_basic_ios_vftable);
    msvcp_ios_base_dtor(raw + OFF_VBASE);
}

}
}
