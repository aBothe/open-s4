/* game/unnamed/PairedBufferRecord.cpp - 0x4549F0, the element destructor of the 350-record array at 0x72E148 */
#include "engine/ExeImage.hpp"
#include "game/unnamed/PairedBufferRecord.hpp"
#include "msvc6_ehvec.h"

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

namespace {

/* the guard byte of the at-exit destructor (bit 0) */
uint8_t &ArrayDestroyGuard()
{
    return *reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x0072C448u));
}

/* the array of 350 records at 0x72E148 */
const uintptr_t kRecordArrayAddress = EXE_ADDRESS(0x0072E148u);
constexpr uint32_t kRecordArrayCount = 0x15Eu;

/* the element destructor 0x4549F0 as the CRT iterator calls it (thiscall, the element address) */
void CC_THISCALL DestroyRecordElement(void *element)
{
    reinterpret_cast<PairedBufferRecord *>(element)->Destroy();
}

} /* namespace */

/* 0x454990: the guard bit is set before the iterator runs, as the original does */
void PairedBufferRecord::DestroyArrayAtExit()
{
    uint8_t &guard = ArrayDestroyGuard();
    if ((guard & 1u) != 0)
        return;
    guard = static_cast<uint8_t>(guard | 1u);
    msvc6::EhVectorDestructorIterator(reinterpret_cast<void *>(kRecordArrayAddress), sizeof(PairedBufferRecord),
                                      static_cast<int32_t>(kRecordArrayCount), DestroyRecordElement);
}

} /* namespace game::unnamed */

/* 0x454990 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_PairedBufferRecord_DestroyArrayAtExit(void)
{
    game::unnamed::PairedBufferRecord::DestroyArrayAtExit();
    S4R_NO_TAIL_JUMP();
}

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
