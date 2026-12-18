/**
 * @file CAITaskForceReservoir.cpp
 * @brief CAITaskForceReservoir (namespace game::ai::taskforce): slot 4 (0x50CAF0, Unused)
 * @details
 *   Slot 4 returns -1 and ignores its argument (stdcall, ret 4). Slot 2 (0x50CB30) and slot 10 (0x50CB20) are in
 *   CAITaskForce.cpp; slot 3 (0x514750) is the base CAITaskForce::Delete.
 *   The vtable is 0x5F6958. Slot 2 (0x50CB30) is the scalar deleting destructor (base DtorBody 0x514720, then delete when bit 0 is set);
 *   slot 4 (0x50CAF0, Unused: always -1, stdcall, ret 4) is a static member; slot 10 (0x50CB20) is empty. Slot 3 is the base Delete (0x514750).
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

}

int32_t CC_STDCALL S4R_CAITaskForceReservoir_Slot4_50CAF0(void *arg)
{
    return game::ai::taskforce::CAITaskForceReservoir::Unused(arg);
}
