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

    /* 0x1980A940 (thiscall, four arguments; ret 0x10; returns this): the base is built as an empty EcoListNode, the four
     * arguments are stored at +0x0C, +0x10, +0x14 and +0x2C, the vtable becomes 0x19816270 and the owned list (+0x30) is a new
     * EcoNodeList (12 bytes from operator new; null when the allocation fails). The original's exception frame is not
     * reproduced: a throw from the list constructor runs no cleanup. */
    EcoNodeHoldingList *Construct(int32_t firstValue, int32_t secondValue, int32_t thirdValue, int32_t fourthValue);

    /* 0x1980A9D0 (thiscall, one argument: flags; ret 4; returns this): DestructBody(); when bit 0 of flags is set, the block
     * is freed with the DLL's operator delete. */
    EcoNodeHoldingList *DeletingDestructor(uint8_t flags);

    /* 0x19816270 is the vtable of this class (the original table address) */
    static constexpr uintptr_t kVtableAddress = 0x19816270u;

    EcoListNode listNode;        /* +0x00 .. +0x0B: the base part (vtable, next, index) */
    int32_t firstValue;          /* +0x0C: first argument of Construct (meaning not known) */
    int32_t secondValue;         /* +0x10: second argument of Construct (meaning not known) */
    int32_t thirdValue;          /* +0x14: third argument of Construct (meaning not known) */
    uint8_t unknown18[0x14];     /* +0x18 .. +0x2B: not known */
    int32_t fourthValue;         /* +0x2C: fourth argument of Construct (meaning not known) */
    EcoNodeList *list;           /* +0x30: the owned list; cleared and freed by the destructor body */
};

static_assert(offsetof(EcoNodeHoldingList, listNode) == 0x00, "EcoNodeHoldingList::listNode");
static_assert(offsetof(EcoNodeHoldingList, firstValue) == 0x0C, "EcoNodeHoldingList::firstValue");
static_assert(offsetof(EcoNodeHoldingList, thirdValue) == 0x14, "EcoNodeHoldingList::thirdValue");
static_assert(offsetof(EcoNodeHoldingList, fourthValue) == 0x2C, "EcoNodeHoldingList::fourthValue");
static_assert(offsetof(EcoNodeHoldingList, list) == 0x30, "EcoNodeHoldingList::list");

/* hook thunks (defined in EcoNodeHoldingList.cpp) */
void CC_THISCALL S4R_EcoNodeHoldingList_DestructBody(EcoNodeHoldingList *self);
EcoNodeHoldingList *CC_THISCALL S4R_EcoNodeHoldingList_Construct(EcoNodeHoldingList *self, int32_t firstValue, int32_t secondValue,
                                                                 int32_t thirdValue, int32_t fourthValue);
EcoNodeHoldingList *CC_THISCALL S4R_EcoNodeHoldingList_DeletingDestructor(EcoNodeHoldingList *self, uint8_t flags);

} /* namespace engine::economyai */

#endif
