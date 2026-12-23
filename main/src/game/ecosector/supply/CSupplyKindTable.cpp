/**
 * @file CSupplyKindTable.cpp
 * @brief CSupplyKindTable (CSupplyKindTable.hpp, guess: the std::map<int, map<int, int>> of CBuildingSupplyPriority)
 * @details
 *   `Insert` (0x48C8C0, hook) and `At` (0x48C370, `operator[]`, hook). Ported tree internals: IncrementNode (0x48E240), DecrementNode (0x48EB20); the new header and the copy of a map are CSupplyKindMap::InitHeader (0x48E130) and CopyElements (0x48E000). Boundary, original: the tree internals 0x48E2B0 (insert at a position) and 0x48D080 (the second copy of insert, called by `At`).
 */
#include "s4.h"
#include "game/ecosector/supply/CSupplyKindTable.hpp"
#include "game/ecosector/supply/SupplyKindTableNil.hpp"

namespace game::ecosector::supply {

namespace {

/* tree internals, still original */
typedef SupplyKindTableNode Node;
#define ORIG_48E2B0_InsertAt  ((Node **(CC_THISCALL *)(CSupplyKindTable *, Node **, Node *, Node *, const SupplyKindTableEntry *))0x0048E2B0)
#define ORIG_48D080_Insert    ((void (CC_THISCALL *)(CSupplyKindTable *, SupplyInsertResult<Node> *, const SupplyKindTableEntry *))0x0048D080)

}

/* 0x48C8C0 */
SupplyInsertResult<SupplyKindTableNode> *CSupplyKindTable::Insert(SupplyInsertResult<SupplyKindTableNode> *result,
                                                                  const SupplyKindTableEntry *entry)
{
    Node *head = map.head;
    Node *parent = head;
    Node *node = head->parent;
    bool less = true;
    while (node != SupplyKindTableNil::Node()) {
        parent = node;
        less = entry->kind < node->value.kind;
        node = less ? node->left : node->right;
    }

    Node *slot;
    if (!map.multi) {
        Node *previous = parent;
        bool mayExist = true;
        if (less) {
            if (parent == head->left)
                mayExist = false;                  /* 0x48C934: before the first element */
            else
                DecrementNode(&previous);
        }
        if (mayExist && previous->value.kind >= entry->kind) {   /* 0x48C96F: jge */
            result->node = previous;
            result->inserted = 0;
            return result;
        }
    }
    result->node = *ORIG_48E2B0_InsertAt(this, &slot, node, parent, entry);
    result->inserted = 1;
    return result;
}

/* 0x48E5B0: the walk to the left until the left child is the nil sentinel */
SupplyKindTableNode *CSupplyKindTable::Leftmost(SupplyKindTableNode *node)
{
    SupplyKindTableNode *nil = SupplyKindTableNil::Node();
    while (node->left != nil)
        node = node->left;
    return node;
}

/* 0x48E240 (thiscall, ret 0; no this): the successor of *it. Same walk as the map's, on the table's nil sentinel */
void CSupplyKindTable::IncrementNode(Node **it)
{
    Node *nil = SupplyKindTableNil::Node();
    Node *cur = *it;
    if (cur->right != nil) {
        Node *n = cur->right;
        while (n->left != nil)
            n = n->left;
        *it = n;
        return;
    }
    Node *p = cur->parent;
    if (cur == p->right) {
        do {
            *it = p;
            p = p->parent;
        } while (*it == p->right);
    }
    if ((*it)->right != p)
        *it = p;
}

/* 0x48EB20 (thiscall, ret 0; no this): the predecessor of *it; the colour is at +0x20 of the table node */
void CSupplyKindTable::DecrementNode(Node **it)
{
    Node *nil = SupplyKindTableNil::Node();
    Node *cur = *it;
    if (cur->color == 0 && cur->parent->parent == cur) {
        *it = cur->right;
        return;
    }
    if (cur->left != nil) {
        Node *x = cur->left;
        while (x->right != nil)
            x = x->right;
        *it = x;
        return;
    }
    Node *p = cur->parent;
    if (cur == p->left) {
        do {
            *it = p;
            p = p->parent;
        } while (*it == p->left);
    }
    *it = p;
}

/* 0x48C370: value_type(kind, map()) with its two temporaries, then insert */
CSupplyKindMap *CSupplyKindTable::At(const int *kind)
{
    CSupplyKindMap empty;
    empty.map.compare = 0;          /* the original copies uninitialised stack bytes of the empty functors */
    empty.map.alloc = 0;
    empty.map.multi = 0;
    empty.InitHeader();             /* 0x48E130 */

    SupplyKindTableEntry entry;
    entry.kind = *kind;
    entry.priorities.map.compare = empty.map.compare;
    entry.priorities.map.alloc = empty.map.alloc;
    entry.priorities.map.multi = empty.map.multi;
    entry.priorities.InitHeader();  /* 0x48E130 */
    entry.priorities.CopyElements(empty);   /* 0x48E000 */

    SupplyInsertResult<Node> result;
    ORIG_48D080_Insert(this, &result, &entry);

    entry.priorities.Destroy();     /* the two inlined ~map of the temporaries */
    empty.Destroy();
    return &result.node->value.priorities;
}

}

game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *CC_THISCALL S4R_CSupplyKindTable_Insert(
    game::ecosector::supply::CSupplyKindTable *self, game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *result,
    const game::ecosector::supply::SupplyKindTableEntry *entry)
{
    return self->Insert(result, entry);
}

game::ecosector::supply::CSupplyKindMap *CC_THISCALL S4R_CSupplyKindTable_At(game::ecosector::supply::CSupplyKindTable *self, const int *kind)
{
    return self->At(kind);
}

game::ecosector::supply::SupplyKindTableNode *CC_CDECL S4R_CSupplyKindTable_Leftmost(game::ecosector::supply::SupplyKindTableNode *node)
{
    game::ecosector::supply::SupplyKindTableNode *r = game::ecosector::supply::CSupplyKindTable::Leftmost(node);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_FASTCALL S4R_CSupplyKindTable_IncrementNode(game::ecosector::supply::SupplyKindTableNode **it)
{
    game::ecosector::supply::CSupplyKindTable::IncrementNode(it);
}

void CC_FASTCALL S4R_CSupplyKindTable_DecrementNode(game::ecosector::supply::SupplyKindTableNode **it)
{
    game::ecosector::supply::CSupplyKindTable::DecrementNode(it);
}
