/*
 * EcoNodeHoldingList.cpp - see EcoNodeHoldingList.hpp.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeHoldingList.hpp"

namespace engine::economyai {

/* 0x1980A940 */
EcoNodeHoldingList::EcoNodeHoldingList(int32_t firstValueArgument, int32_t secondValueArgument, int32_t thirdValueArgument,
                                       int32_t fourthValueArgument)
{
    firstValue = firstValueArgument;
    secondValue = secondValueArgument;
    thirdValue = thirdValueArgument;
    fourthValue = fourthValueArgument;
    void *block = operator new(sizeof(EcoNodeList));
    list = block != nullptr ? ::new (block) EcoNodeList() : nullptr;
}

/* 0x1980A9F0 */
EcoNodeHoldingList::~EcoNodeHoldingList()
{
    if (list != nullptr) {
        list->Clear();
        operator delete(list);
    }
}

} /* namespace engine::economyai */
