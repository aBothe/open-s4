/**
 * @file CAITaskForceReservoir.cpp
 * @brief CAITaskForceReservoir (namespace game::ai::taskforce): slot 4 (0x50CAF0, Unused) and slot 3 (0x514750, ReleaseObject)
 * @details
 *   Slot 4 returns -1 and ignores its argument (stdcall, ret 4). Slot 3 releases an object: when the pointer is not null, its
 *   virtual slot 2 is called with 1 (thiscall, the object is the this pointer). Both are static members: neither uses the task
 *   force's fields. The original's slot 3 calls through the object's vtable at +8, which is VFUNC(obj, 2).
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"

namespace game::ai::taskforce {

/* 0x50CAF0 (slot 4, stdcall, one argument; ret 4): always -1 */
int32_t CAITaskForceReservoir::Unused(void *arg)
{
    (void)arg;
    return -1;
}

/* 0x514750 (slot 3, thiscall; ret 0): a null object does nothing; otherwise its virtual slot 2 is called with 1 */
void CAITaskForceReservoir::ReleaseObject(void *obj)
{
    if (obj == nullptr)
        return;
    ((void(CC_THISCALL *)(void *, int32_t))VFUNC(obj, 2))(obj, 1);
}

}

int32_t CC_STDCALL S4R_CAITaskForceReservoir_Slot4_50CAF0(void *arg)
{
    return game::ai::taskforce::CAITaskForceReservoir::Unused(arg);
}

void CC_THISCALL S4R_CAITaskForceReservoir_Slot3_514750(void *obj)
{
    game::ai::taskforce::CAITaskForceReservoir::ReleaseObject(obj);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
