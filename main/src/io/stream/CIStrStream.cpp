/*
 * CIStrStream.cpp - the std::istrstream wrapper of io/stream/CIStrStream.hpp. The calls and their order are those the
 * original's settler loader (0x454DD0) inlines. The strstreambuf constructor 0x455060 is library code emitted into
 * S4_Main and is called there.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/stream/CIStrStream.hpp"
#include "msvc6_msvcp.h"

namespace io {
namespace stream {

namespace {

constexpr int OFF_STREAMBUF = 0x08; /* the strstreambuf */
constexpr int OFF_VBASE     = 0x58; /* the ios_base of the most derived object */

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

void SetVtable(void *object, uint32_t vftable)
{
    *static_cast<uint32_t *>(object) = vftable;
}

/* S4_Main's vbtable and vftable of std::istrstream */
const uint32_t ISTRSTREAM_VBTABLE = EXE_ADDRESS(0x005C91A4);
const uint32_t ISTRSTREAM_VFTABLE = EXE_ADDRESS(0x005C91A0);

using StrStreamBufCtorFn = void *(CC_THISCALL *)(void *self, const char *text, int count);

}

uint32_t CIStrStream::Construct(const char *text)
{
    SetVtable(raw, ISTRSTREAM_VBTABLE);
    msvcp_ios_base_ctor(raw + OFF_VBASE);
    *reinterpret_cast<void **>(raw + OFF_VBASE) = msvcp_basic_ios_vftable;
    msvcp_istream_ctor(raw, raw + OFF_STREAMBUF, false, 0);
    reinterpret_cast<StrStreamBufCtorFn>(EXE_ADDRESS(0x00455060))(raw + OFF_STREAMBUF, text, 0);
    IosBase &ios = VBase(raw);
    SetVtable(&ios, ISTRSTREAM_VFTABLE);
    const uint32_t old = ios.exceptMask;
    ios.exceptMask = 6; /* exceptions(badbit | failbit) */
    msvcp_ios_base_clear(&ios, ios.state, false);
    return old;
}

void CIStrStream::RestoreMask(uint32_t old)
{
    IosBase &ios = VBase(raw);
    ios.exceptMask = old & 7;
    msvcp_ios_base_clear(&ios, ios.state, false);
}

void CIStrStream::Destroy()
{
    IosBase &ios = VBase(raw);
    msvcp_istrstream_dtor(&ios);
    ios.vftable = msvcp_basic_ios_vftable;
    msvcp_ios_base_dtor(&ios);
}

}
}
