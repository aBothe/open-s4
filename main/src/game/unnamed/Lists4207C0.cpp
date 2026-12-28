/* game/unnamed/Lists4207C0.cpp - 0x4207C0 (thiscall, no arguments; ret 0): see Lists4207C0.hpp.
   The EH table of the original (funcinfo 0x60E4B0): state 2 unwinds +0x2E0, then state 1 +0x2D0, then state 0 +0x2C0, each
   with EcoVector::ReleaseStorage (0x417DB0 and 0x423910, the same code). The body sets the state to 2 before the storages
   at +0x344..+0x304 and the EcoVector +0x2F0, to 1 before +0x2E0, to 0 before +0x2D0, and to -1 before +0x2C0.
   Each EcoVector's element destruction is the original's stub 0x417E00 (thiscall, two arguments: begin, end; ret 8; no effect),
   called by address to keep the steps. */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "UnwindGuard.hpp"
#include "game/unnamed/Lists4207C0.hpp"

namespace game::unnamed {

namespace {

/* 0x417E00 (thiscall, two stack arguments first, last; ret 8): the element destruction of an EcoVector (no effect) */
typedef void (CC_THISCALL *RangeDestroyFn)(void *self, uint32_t first, uint32_t last);
const uintptr_t kRangeDestroyAddress = EXE_ADDRESS(0x00417E00u);

/* the element destruction of a vector, called by address */
void DestroyRange(game::ecosector::EcoVector &vector)
{
    reinterpret_cast<RangeDestroyFn>(kRangeDestroyAddress)(&vector, vector.begin, vector.end);
}

} /* namespace */

/* 0x417DB0 (the storage release of the triple with the begin at +0): operator delete of begin, then the three words are zeroed */
void Lists4207C0::DwordStorage::ReleaseStorage()
{
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(begin)));
    begin = 0;
    end = 0;
    capacity = 0;
}

/* 0x4207C0 (thiscall, no arguments; ret 0): see the file header */
void Lists4207C0::Release()
{
    /* the unwind state: a state s runs its release and then moves to the state s - 1 (the chain of the original's EH table) */
    int state = 2;
    msvc6::UnwindGuard unwind([this, &state] {
        while (state >= 0) {
            switch (state) {
            case 2:
                vectorTwoE0.ReleaseStorage();
                break;
            case 1:
                vectorTwoD0.ReleaseStorage();
                break;
            default:
                vectorTwoC0.ReleaseStorage();
                break;
            }
            --state;
        }
    });

    storage344.ReleaseStorage();
    storage334.ReleaseStorage();
    storage324.ReleaseStorage();
    storage314.ReleaseStorage();
    storage304.ReleaseStorage();
    DestroyRange(vectorTwoF0);
    vectorTwoF0.ReleaseStorage();

    state = 1;
    DestroyRange(vectorTwoE0);
    vectorTwoE0.ReleaseStorage();

    state = 0;
    DestroyRange(vectorTwoD0);
    vectorTwoD0.ReleaseStorage();

    state = -1;
    vectorTwoC0.ReleaseStorage();
    unwind.Dismiss();
}

} /* namespace game::unnamed */

/* 0x4207C0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_Lists4207C0_Release(game::unnamed::Lists4207C0 *self)
{
    self->Release();
    S4R_NO_TAIL_JUMP();
}
