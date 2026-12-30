/*
 * EcoNodeList.hpp - the list container of EconomyAI.dll: a singly linked list of EcoNode records (the node base is
 * EcoListNode) with a position index, a count and a cursor for the index search. The class name is a guess.
 * Rebuilt: 0x19802C10..0x19802E40 (Clear is in EcoNodeList_Clear.cpp; 0x19802C20 jumps to it).
 */
#ifndef S4R_ECONOMYAI_ECONODELIST_HPP
#define S4R_ECONOMYAI_ECONODELIST_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

struct EcoNode;

class EcoNodeList {
public:
    void Construct();                                        /* 0x19802C10 */
    void Destruct();                                         /* 0x19802C20: a jump to Clear */
    int32_t Append(EcoListNode *node);                       /* 0x19802C30 */
    EcoListNode *FindByIndex(int32_t index) const;           /* 0x19802CC0 */
    int32_t RenumberNodes();                                 /* 0x19802CF0 */
    int32_t InsertAt(EcoListNode *node, int32_t index);      /* 0x19802D30 */
    int32_t RemoveAt(int32_t index);                         /* 0x19802DC0 */
    int32_t Remove(EcoListNode *node);                       /* 0x19802E30 */
    void Clear();                                            /* 0x19802E40 (reached from 0x19802C20 by a jump) */

    /* the head and the cursor seen as the node base */
    EcoListNode *&First() { return reinterpret_cast<EcoListNode *&>(head); }
    EcoListNode *First() const { return reinterpret_cast<EcoListNode *>(head); }
    EcoListNode *&Cursor() { return reinterpret_cast<EcoListNode *&>(cursor); }
    EcoListNode *Cursor() const { return reinterpret_cast<EcoListNode *>(cursor); }

    EcoNode *head;   /* +0x00 first node, linked by EcoNode::next */
    int32_t count;   /* +0x04 number of nodes */
    EcoNode *cursor; /* +0x08 node the index search starts from */
};

static_assert(offsetof(EcoNodeList, head) == 0x00, "EcoNodeList::head");
static_assert(offsetof(EcoNodeList, count) == 0x04, "EcoNodeList::count");
static_assert(offsetof(EcoNodeList, cursor) == 0x08, "EcoNodeList::cursor");

EcoNodeList *CC_THISCALL S4R_EcoNodeList_Construct(EcoNodeList *self);
int32_t CC_THISCALL S4R_EcoNodeList_Append(EcoNodeList *self, EcoListNode *node);
EcoListNode *CC_THISCALL S4R_EcoNodeList_FindByIndex(EcoNodeList *self, int32_t index);
int32_t CC_THISCALL S4R_EcoNodeList_RenumberNodes(EcoNodeList *self);
int32_t CC_THISCALL S4R_EcoNodeList_InsertAt(EcoNodeList *self, EcoListNode *node, int32_t index);
int32_t CC_THISCALL S4R_EcoNodeList_RemoveAt(EcoNodeList *self, int32_t index);
int32_t CC_THISCALL S4R_EcoNodeList_Remove(EcoNodeList *self, EcoListNode *node);
void CC_THISCALL S4R_EcoNodeList_Clear(EcoNodeList *self);
void CC_THISCALL S4R_EcoNodeList_Destruct(EcoNodeList *self);

} /* namespace engine::economyai */

#endif
