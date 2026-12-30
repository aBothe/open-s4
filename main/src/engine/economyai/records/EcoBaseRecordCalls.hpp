/*
 * EcoBaseRecordCalls.hpp - calls shared by the EconomyAI.dll record classes (EcoBudgetEstimate, EcoTaskRecord and others).
 * Every record starts with EcoListNode (nodes/EcoListNode.hpp): the table, +4 next and +8 index.
 */
#ifndef S4R_ECONOMYAI_ECOBASERECORDCALLS_HPP
#define S4R_ECONOMYAI_ECOBASERECORDCALLS_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

/* 0x19802C90 (thiscall, ret 0): the base constructor, the table of EcoListNode, +4 = 0, +8 = 0. */
inline void ConstructBaseRecord(void *self)
{
    EcoListNode::ConstructBase(self);
}

/* 0x19805090, 0x19805270, 0x19805A40, 0x19806050 and 0x19806E10 (the last one after its work): store the base
 * vtable only. Each derived record's destructor steps down to the base vtable this way before it frees its memory. */
inline void StepDownToBaseRecordVtable(void *self)
{
    EcoListNode::StoreBaseVtable(self);
}

} /* namespace engine::economyai */

#endif
