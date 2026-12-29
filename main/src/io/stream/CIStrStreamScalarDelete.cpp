/* io/stream/CIStrStreamScalarDelete.cpp - 0x455180: scalar deleting destructor of a CIStrStream, entered with ecx = its ios_base
   sub-object (the virtual base at +0x58). The original: the object start is ecx - 0x58; the istrstream destructor
   (??1istrstream@std@@UAE@XZ) and the basic_ios destructor (??1?$basic_ios@DU?$char_traits@D@std@@@std@@UAE@XZ) run with ecx = the
   ios sub-object; then operator delete of the object start when bit 0 of the flag argument is set; returns the object start. */
#include "io/stream/CIStrStreamIos.hpp"
#include "s4.h"
#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "io/stream/CIStrStreamScalarDelete.hpp"

namespace {

/* the offset of the ios_base virtual base within the CIStrStream object (io/stream/CIStrStream.hpp) */
constexpr uintptr_t kIosBaseOffset = 0x58;

}

void *io::stream::CIStrStreamIos::DeletingDestructor(uint32_t flags)
{
    return S4R_CIStrStreamScalarDelete_455180(this, flags);
}

void *CC_THISCALL S4R_CIStrStreamScalarDelete_455180(void *iosBase, uint32_t flags)
{
    void *const object = reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(iosBase) - kIosBaseOffset);
    msvcp_istrstream_dtor(iosBase);
    msvcp_basic_ios_dtor(iosBase);
    if (flags & 1)
        msvc6::OperatorDelete(object);
    S4R_NO_TAIL_JUMP();
    return object;
}
