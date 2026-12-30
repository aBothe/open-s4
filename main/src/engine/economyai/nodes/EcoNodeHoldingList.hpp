/*
 * EcoNodeHoldingList.hpp - a value node of EconomyAI.dll that also owns an EcoNodeList at +0x30 (DLL table 0x19816270;
 * 0x1980A940, 0x1980A9D0, 0x1980A9F0). Its constructor and destructor run those of EcoValueListNode (0x1980A8C0, 0x1980A930).
 * The class name is a guess from the destructor, which clears and frees the list.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONODEHOLDINGLIST_HPP
#define S4R_ENGINE_ECONOMYAI_ECONODEHOLDINGLIST_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoValueListNode.hpp"

namespace engine::economyai {

class EcoNodeHoldingList final : public EcoValueListNode {
public:
    /* 0x1980A940 (thiscall, four arguments; ret 0x10): the owned list is a new EcoNodeList (null when the allocation fails).
     * The original's exception frame is not reproduced. */
    EcoNodeHoldingList(int32_t firstValue, int32_t secondValue, int32_t thirdValue, int32_t fourthValue);
    /* 0x1980A9F0 (destructor body) */
    ~EcoNodeHoldingList() override;

    int32_t fourthValue;         /* +0x2C: fourth argument of the constructor (meaning not known) */
    EcoNodeList *list;           /* +0x30 */
};

static_assert(offsetof(EcoNodeHoldingList, fourthValue) == 0x2C, "EcoNodeHoldingList::fourthValue");
static_assert(offsetof(EcoNodeHoldingList, list) == 0x30, "EcoNodeHoldingList::list");
static_assert(sizeof(EcoNodeHoldingList) == 0x34, "EcoNodeHoldingList size");

} /* namespace engine::economyai */

#endif
