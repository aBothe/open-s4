/* game/unnamed/PairedBufferRecord.cpp - 0x4549F0, the element destructor of the 350-record array at 0x72E148 */
#include "game/unnamed/PairedBufferRecord.hpp"

namespace game::unnamed {

/* 0x4549C0: both vectors empty; the allocator bytes (+0x08 and +0x18) are written as 0 (see the header) */
PairedBufferRecord *PairedBufferRecord::Construct()
{
    unknown08[0] = 0;
    firstBegin = nullptr;
    firstEnd = nullptr;
    firstCapacity = nullptr;
    unknown18[0] = 0;
    secondBegin = nullptr;
    secondEnd = nullptr;
    secondCapacity = nullptr;
    return this;
}

/* 0x4549F0: the second buffer first, then the first one; each is cleared after it is freed */
void PairedBufferRecord::Destroy()
{
    msvc6::OperatorDelete(secondBegin);
    secondBegin = nullptr;
    secondEnd = nullptr;
    secondCapacity = nullptr;
    msvc6::OperatorDelete(firstBegin);
    firstBegin = nullptr;
    firstEnd = nullptr;
    firstCapacity = nullptr;
}

} /* namespace game::unnamed */

/* 0x4549F0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_PairedBufferRecord_Destroy(game::unnamed::PairedBufferRecord *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}

/* 0x4549C0 (thiscall, no arguments; ret 0; returns this) */
game::unnamed::PairedBufferRecord *CC_THISCALL S4R_PairedBufferRecord_Construct(game::unnamed::PairedBufferRecord *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
    return self;
}
