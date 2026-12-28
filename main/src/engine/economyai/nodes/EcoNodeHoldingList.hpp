/*
 * EcoNodeHoldingList.hpp - a list node of EconomyAI.dll that owns an EcoNodeList at +0x30 (vtable 0x19816270; destructor body
 * 0x1980A9F0). The class name is a guess from that destructor: the body clears and frees the list, then sets the base vtable.
 * The constructor and the scalar deleting destructor (0x1980A9D0) are not in this port; the bytes between the base part and +0x30
 * are not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONODEHOLDINGLIST_HPP
#define S4R_ENGINE_ECONOMYAI_ECONODEHOLDINGLIST_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoNodeHoldingList {
public:
    /* 0x1980A9F0 (thiscall, no arguments; ret 0): destructor body. The vtable becomes 0x19816270, the owned list (+0x30) is cleared
     * and freed when it is not null, then the base destructor body 0x1980A930 runs. The EH frame of the listing is not reproduced. */
    void DestructBody();

    /* 0x19816270 is the vtable of this class (the original table address) */
    static constexpr uintptr_t kVtableAddress = 0x19816270u;

    EcoListNode listNode;        /* +0x00 .. +0x0B: the base part (vtable, next, index) */
    uint8_t unknown0C[0x24];     /* +0x0C .. +0x2F: not known */
    EcoNodeList *list;           /* +0x30: the owned list; cleared and freed by the destructor body */
};

static_assert(offsetof(EcoNodeHoldingList, listNode) == 0x00, "EcoNodeHoldingList::listNode");
static_assert(offsetof(EcoNodeHoldingList, list) == 0x30, "EcoNodeHoldingList::list");

/* hook thunk (defined in EcoNodeHoldingList.cpp) */
void CC_THISCALL S4R_EcoNodeHoldingList_DestructBody(EcoNodeHoldingList *self);

} /* namespace engine::economyai */

#endif
