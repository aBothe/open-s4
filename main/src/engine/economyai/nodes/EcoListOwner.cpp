/*
 * EcoListOwner.cpp - the list owner of EconomyAI.dll (see EcoListOwner.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListOwner.hpp"

namespace engine::economyai {

/* 0x19802690 */
EcoListOwner::EcoListOwner()
{
    void *block = operator new(sizeof(EcoNodeList));
    list = block != nullptr ? ::new (block) EcoNodeList() : nullptr;
}

/* 0x19802700 */
void EcoListOwner::ReleaseList()
{
    if (list != nullptr) {
        list->Clear();
        operator delete(list);
    }
}

/* 0x19802720 */
int32_t EcoListOwner::ListCount() const
{
    return list->count;
}

/* 0x19802730 */
EcoListNode *EcoListOwner::FindListNodeByIndex(int32_t index) const
{
    return list->FindByIndex(index);
}

} /* namespace engine::economyai */
