/**
 * @file CSupplyKindTable.cpp
 * @brief CSupplyKindTable (CSupplyKindTable.hpp, guess: the std::map<int, map<int, int>> of CBuildingSupplyPriority)
 * @details
 *   `Insert` (0x48C8C0, hook) and `At` (0x48C370, `operator[]`, hook). Boundary, original: the tree internals 0x48E2B0 (insert at a position), 0x48EB20 (iterator decrement), 0x48D080 (the second copy of insert, called by `At`), 0x48E130 (new header) and 0x48E000 (copy of a CSupplyKindMap).
 */
#include "s4.h"
#include "game/ecosector/supply/CSupplyKindTable.hpp"
#include "game/ecosector/supply/SupplyKindTableNil.hpp"

namespace game::ecosector::supply {

namespace {

/* tree internals, still original */
typedef SupplyKindTableNode Node;
#define ORIG_48E2B0_InsertAt  ((Node **(CC_THISCALL *)(CSupplyKindTable *, Node **, Node *, Node *, const SupplyKindTableEntry *))0x0048E2B0)
#define ORIG_48EB20_Decrement ((void (CC_THISCALL *)(Node **))0x0048EB20)
#define ORIG_48D080_Insert    ((void (CC_THISCALL *)(CSupplyKindTable *, SupplyInsertResult<Node> *, const SupplyKindTableEntry *))0x0048D080)
#define ORIG_48E130_InitMap   ((void (CC_THISCALL *)(CSupplyKindMap *))0x0048E130)
#define ORIG_48E000_CopyMap   ((void (CC_THISCALL *)(CSupplyKindMap *, const CSupplyKindMap *))0x0048E000)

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
                ORIG_48EB20_Decrement(&previous);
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

/* 0x48C370: value_type(kind, map()) with its two temporaries, then insert */
CSupplyKindMap *CSupplyKindTable::At(const int *kind)
{
    CSupplyKindMap empty;
    empty.map.compare = 0;          /* the original copies uninitialised stack bytes of the empty functors */
    empty.map.alloc = 0;
    empty.map.multi = 0;
    ORIG_48E130_InitMap(&empty);

    SupplyKindTableEntry entry;
    entry.kind = *kind;
    entry.priorities.map.compare = empty.map.compare;
    entry.priorities.map.alloc = empty.map.alloc;
    entry.priorities.map.multi = empty.map.multi;
    ORIG_48E130_InitMap(&entry.priorities);
    ORIG_48E000_CopyMap(&entry.priorities, &empty);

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
