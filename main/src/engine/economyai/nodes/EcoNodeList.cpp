/*
 * EcoNodeList.cpp - the list container of EconomyAI.dll (see EcoNodeList.hpp). The thunks at the bottom keep the calling
 * convention and the ret N of each original entry. Nodes are freed through their vtable slot 0, as the original does.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

namespace {

/* Calls slot 0 of a node's vtable (the scalar deleting destructor) with flag 1, as the original does: push 1; call [vptr]. */
void DeleteNodeThroughVtable(EcoListNode *node)
{
    auto deletingDestructor = reinterpret_cast<EcoListNode *(CC_THISCALL *)(EcoListNode *, uint8_t)>(VFUNC(node, 0));
    deletingDestructor(node, 1);
}

} /* namespace */

/* 0x19802C10 (thiscall, ret 0): mov eax,ecx; xor ecx,ecx; mov [eax],ecx; mov [eax+4],ecx; mov [eax+8],ecx; ret */
void EcoNodeList::Construct()
{
    head = nullptr;
    count = 0;
    cursor = nullptr;
}

/* 0x19802C30 (thiscall, ret 4; returns 1):
 *   empty list: first = node, cursor = node, node.next = 0, renumber.
 *   otherwise: walk to the last node, last.next = node, node.next = 0, cursor = node, renumber.
 * The renumbering is a call of 0x19802CF0; eax is set to 1 after it. */
int32_t EcoNodeList::Append(EcoListNode *node)
{
    if (First() == nullptr) {
        First() = node;
        Cursor() = node;
        node->next = nullptr;
        RenumberNodes();
        return 1;
    }
    EcoListNode *last = First();
    while (last->next != nullptr)
        last = last->next;
    last->next = node;
    node->next = nullptr;
    Cursor() = node;
    RenumberNodes();
    return 1;
}

/* 0x19802CC0 (thiscall, ret 4; returns the node or 0). Start: the cursor when it exists and cursor.index <= index (signed,
 * jle), else the first node. The walk compares each node's index with the wanted one. */
EcoListNode *EcoNodeList::FindByIndex(int32_t index) const
{
    EcoListNode *node = (Cursor() != nullptr && Cursor()->index <= index) ? Cursor() : First();
    for (; node != nullptr; node = node->next) {
        if (node->index == index)
            return node;
    }
    return nullptr;
}

/* 0x19802CF0 (thiscall, ret 0; eax = count): the first node gets index 0 and each following node the next number; the
 * count is stored at +4 and left in eax (the hook returns it, callers of the original read it). An empty list stores 0. */
int32_t EcoNodeList::RenumberNodes()
{
    int32_t number = 0;
    for (EcoListNode *node = First(); node != nullptr; node = node->next) {
        node->index = number;
        ++number;
    }
    count = number;
    return number;
}

/* 0x19802D30 (thiscall, two stack arguments: node, index; ret 8; returns count). The listing's compare is `count > index`
 * (jg): with count <= index the node is appended (Append, then renumber again, as the original does). Otherwise the walk
 * from the first node looks for index. When it is found: node.next = that node; the node becomes the first node when index
 * is 0, else the predecessor's next. When no node has the index, the node is not linked, and the list is renumbered. */
int32_t EcoNodeList::InsertAt(EcoListNode *node, int32_t index)
{
    node->next = nullptr;
    if (count <= index) {
        Append(node);
        RenumberNodes();
        return count;
    }

    EcoListNode *predecessor = First();
    EcoListNode *candidate = First();
    while (candidate != nullptr) {
        if (candidate->index == index) {
            node->next = candidate;
            if (index == 0)
                First() = node;
            else
                predecessor->next = node;
            RenumberNodes();
            return count;
        }
        predecessor = candidate;
        candidate = candidate->next;
    }
    RenumberNodes();
    return count;
}

/* 0x19802DC0 (thiscall, ret 4; returns 1 or 0). The cursor is cleared first.
 * The first node: when its index matches, first = first.next and the old first is deleted through its vtable, then renumber.
 * The first node is read without a null test, as the original does (an empty list faults here: a bug of the original kept).
 * Otherwise the walk keeps the predecessor: when a node matches, predecessor.next = node.next, the node is deleted, renumber. */
int32_t EcoNodeList::RemoveAt(int32_t index)
{
    cursor = nullptr;
    EcoListNode *front = First();
    if (front->index == index) {
        First() = front->next;
        if (front != nullptr)
            DeleteNodeThroughVtable(front);
        RenumberNodes();
        return 1;
    }

    EcoListNode *predecessor = front;
    EcoListNode *candidate = front->next;
    while (candidate != nullptr) {
        if (candidate->index == index) {
            predecessor->next = candidate->next;
            DeleteNodeThroughVtable(candidate);
            RenumberNodes();
            return 1;
        }
        predecessor = candidate;
        candidate = candidate->next;
    }
    return 0;
}

/* 0x19802E30 (thiscall, one stack argument: the node; ret 4): reads the node's index and calls RemoveAt with it. */
int32_t EcoNodeList::Remove(EcoListNode *node)
{
    return RemoveAt(node->index);
}

/* ---- thunks: original calling convention and ret N ---- */

EcoNodeList *CC_THISCALL S4R_EcoNodeList_Construct(EcoNodeList *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
    return self; /* the original leaves this in eax; EcoAllocatedRecord reads it */
}

int32_t CC_THISCALL S4R_EcoNodeList_Append(EcoNodeList *self, EcoListNode *node)
{
    const int32_t result = self->Append(node);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoListNode *CC_THISCALL S4R_EcoNodeList_FindByIndex(EcoNodeList *self, int32_t index)
{
    EcoListNode *result = self->FindByIndex(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeList_RenumberNodes(EcoNodeList *self)
{
    /* the count is returned in eax: the original leaves it there and a caller outside this range reads it */
    const int32_t result = self->RenumberNodes();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeList_InsertAt(EcoNodeList *self, EcoListNode *node, int32_t index)
{
    const int32_t result = self->InsertAt(node, index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeList_RemoveAt(EcoNodeList *self, int32_t index)
{
    const int32_t result = self->RemoveAt(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeList_Remove(EcoNodeList *self, EcoListNode *node)
{
    const int32_t result = self->Remove(node);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
