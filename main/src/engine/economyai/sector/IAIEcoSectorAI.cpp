/*
 * IAIEcoSectorAI.cpp - the CreateEcoSectorAI export of EconomyAI.dll (see IAIEcoSectorAI.hpp).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/IAIEcoSectorAI.hpp"

namespace engine::economyai {

/* 0x19814130 (stdcall, one argument; ret 4):
 *   first = manager[83](); second = manager[32](); third = manager[34]();
 *   object = alloc(0x24); if (object != 0) construct it with (manager, first, second, third); return object */
EcoSectorAiObject *IAIEcoSectorAI::CreateEcoSectorAI(game::ecosector::IAIEcoManager *manager)
{
    const int32_t firstSlotValue = manager->Slot83();
    const int32_t secondSlotValue = manager->Slot32();
    const int32_t thirdSlotValue = manager->Slot34();
    void *const memory = operator new(sizeof(EcoSectorAiObject));
    if (memory == nullptr)
        return nullptr;
    return ::new (memory) EcoSectorAiObject(manager, firstSlotValue, secondSlotValue, thirdSlotValue);
}

} /* namespace engine::economyai */
