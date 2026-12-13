/**
 * @file CAITaskForceGroup.cpp
 * @brief CAITaskForceGroup (namespace game::ai)
 * @details
 *   the owner of the task-force lists: Construct 0x514C90, DtorBody 0x514CC0, ClearAll 0x514D00, AddTaskForce 0x514D30, RemoveTaskForce 0x514D80. CreateTaskForce 0x514CD0 and slots 0 and 1 stay original.
 */

/* game/ai/CAITaskForceGroup.cpp - CAITaskForceGroup: constructor, destructor body, the per-type lists */
#include "s4.h"
#include "game/ai/CAITaskForce.hpp"
#include "game/ai/CAITaskForceGroup.hpp"

namespace game::ai {

/* 0x514C90: mov [edx], VTBL; the 0x22 dwords after the vtable are zeroed; +0x04 = the argument; returns this */
CAITaskForceGroup *CAITaskForceGroup::Construct(uint32_t argument) {
    vtable = VTBL_CAITaskForceGroup;
    uint32_t *words = reinterpret_cast<uint32_t *>(this);
    for (int i = 1; i < 0x23; ++i)
        words[i] = 0;
    arg = argument;
    return this;
}

/* 0x514CC0: mov [ecx], VTBL; jmp 0x514D00 (the lists are cleared) */
void CAITaskForceGroup::DtorBody() {
    vtable = VTBL_CAITaskForceGroup;
    ClearAll();
}

/* 0x514D00: for each list, the first task force is saved with its next one, then deleted through slot 2 with flag 1
   (the deletion unlinks it again, so the list head changes; the saved next pointer is what the loop follows) */
void CAITaskForceGroup::ClearAll() {
    using ScalarDtorFn = CAITaskForce *(CC_THISCALL *)(CAITaskForce *, uint32_t);
    for (int type = 0; type < kTaskForceTypeCount; ++type) {
        CAITaskForce *node = lists[type];
        while (node) {
            CAITaskForce *next = node->listNext;
            reinterpret_cast<ScalarDtorFn>(VFUNC(node, 2))(node, 1);
            node = next;
        }
    }
}

/* 0x514D30 (one argument, ret 4): the task force is put at the head of the list of its type; the counts follow */
void CAITaskForceGroup::AddTaskForce(CAITaskForce *tf) {
    int type = tf->listIndex;
    tf->listPrev = nullptr;
    tf->owner = this;
    tf->listNext = lists[type];
    if (lists[type])
        lists[type]->listPrev = tf;
    lists[type] = tf;
    ++count;
    ++typeCounts[type];
    ++subtypeCounts[tf->subtype];
}

/* 0x514D80 (one argument, ret 4): the neighbours are linked to each other (the head when there is no previous one);
   the counts are decremented without a test (no check against zero, as in the original) */
void CAITaskForceGroup::RemoveTaskForce(CAITaskForce *tf) {
    int type = tf->listIndex;
    CAITaskForce *prev = tf->listPrev;
    CAITaskForce *next = tf->listNext;
    if (prev)
        prev->listNext = next;
    else
        lists[type] = next;
    if (next)
        next->listPrev = prev;
    tf->listPrev = nullptr;
    tf->listNext = nullptr;
    tf->owner = nullptr;
    --count;
    --typeCounts[type];
    --subtypeCounts[tf->subtype];
}

} /* namespace game::ai */

using game::ai::CAITaskForce;
using game::ai::CAITaskForceGroup;

/* 0x514C90 */
CAITaskForceGroup *CC_THISCALL S4R_CAITaskForceGroup_Construct(CAITaskForceGroup *self, uint32_t argument) {
    return self->Construct(argument);
}

/* 0x514CC0 */
void CC_THISCALL S4R_CAITaskForceGroup_DtorBody(CAITaskForceGroup *self) {
    self->DtorBody();
}

/* 0x514D00 */
void CC_THISCALL S4R_CAITaskForceGroup_ClearAll(CAITaskForceGroup *self) {
    self->ClearAll();
}

/* 0x514D30 */
void CC_THISCALL S4R_CAITaskForceGroup_AddTaskForce(CAITaskForceGroup *self, CAITaskForce *tf) {
    self->AddTaskForce(tf);
}

/* 0x514D80 */
void CC_THISCALL S4R_CAITaskForceGroup_RemoveTaskForce(CAITaskForceGroup *self, CAITaskForce *tf) {
    self->RemoveTaskForce(tf);
}
