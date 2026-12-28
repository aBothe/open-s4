/*
 * IAIEcoSectorAI.cpp - the CreateEcoSectorAI export of EconomyAI.dll (see IAIEcoSectorAI.hpp). The manager's slots are
 * virtual calls through its vtable (VFUNC takes the slot index: byte offset 0x14C is slot 83, 0x80 is slot 32, 0x88 is slot 34).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/IAIEcoSectorAI.hpp"

namespace engine::economyai {

namespace {

/* 0x19814828: the allocation wrapper of the DLL, cdecl, one argument (the size) */
constexpr uintptr_t kAllocateAddress = 0x19814828u;
using AllocateFn = void *(CC_CDECL *)(uint32_t);

/* the manager's slots: stdcall, the manager as the only argument, an int-sized result */
using ManagerSlotFn = int32_t(CC_STDCALL *)(void *);

/* the size of the object (0x24 bytes, the listing's push) */
constexpr uint32_t kEcoSectorAiObjectSize = 0x24u;

constexpr uint32_t kManagerSlotFirst = 83u;
constexpr uint32_t kManagerSlotSecond = 32u;
constexpr uint32_t kManagerSlotThird = 34u;

} /* namespace */

/* 0x19814130 (stdcall, one argument; ret 4):
 *   first = manager[83](); second = manager[32](); third = manager[34]();
 *   object = alloc(0x24); if (object != 0) object->Initialize(manager, first, second, third); return object */
EcoSectorAiObject *IAIEcoSectorAI::CreateEcoSectorAI(void *manager)
{
    const int32_t firstSlotValue = reinterpret_cast<ManagerSlotFn>(VFUNC(manager, kManagerSlotFirst))(manager);
    const int32_t secondSlotValue = reinterpret_cast<ManagerSlotFn>(VFUNC(manager, kManagerSlotSecond))(manager);
    const int32_t thirdSlotValue = reinterpret_cast<ManagerSlotFn>(VFUNC(manager, kManagerSlotThird))(manager);
    void *const memory = reinterpret_cast<AllocateFn>(kAllocateAddress)(kEcoSectorAiObjectSize);
    if (memory == nullptr)
        return nullptr;
    /* the first argument of Initialize is the manager itself (the listing pushes esi, the manager) */
    return reinterpret_cast<EcoSectorAiObject *>(memory)->Initialize(static_cast<int32_t>(reinterpret_cast<uintptr_t>(manager)),
                                                                     firstSlotValue, secondSlotValue, thirdSlotValue);
}

/* 0x19814130 thunk: stdcall, one argument, ret 4; returns the object in eax */
EcoSectorAiObject *CC_STDCALL S4R_IAIEcoSectorAI_CreateEcoSectorAI(void *manager)
{
    EcoSectorAiObject *const result = IAIEcoSectorAI::CreateEcoSectorAI(manager);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
