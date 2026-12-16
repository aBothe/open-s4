/**
 * @file CSupplyKindMap.cpp
 * @brief CSupplyKindMap (CSupplyKindMap.hpp, guess: the std::map<int, int> of the supply priorities, MSVC6 _Tree layout, nil 0x779864)
 * @details
 *   Hooks: `Construct` (0x48CC50), `ConstructUnique` (0x48C520), `Destroy` (0x48C6F0), `Insert` (0x48CB60), `At` (0x48C5D0, `operator[]`), `Assign` (0x48CC80, `operator=`). Boundary, original: the tree internals 0x48DC00, 0x48E0F0, 0x48E130, 0x48E1E0, 0x48E680, 0x48E710, 0x48EA90, 0x48EAC0, 0x48ED40.
 */

/*
 * Bug of the original kept: in Destroy the check after the size test compares eax with ecx, which hold the same value
 * (0x48C70D), so its jump to the empty-tree branch is never taken (see BUGS.md). Assign has the same check (0x48CCA7).
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/ecosector/supply/CSupplyKindMap.hpp"
#include "game/ecosector/supply/SupplyKindMapNil.hpp"

namespace game::ecosector::supply {

namespace {

/* the tree internals of the map, still original */
typedef SupplyKindNode Node;
#define ORIG_48DC00_EraseNode   ((void (CC_THISCALL *)(CSupplyKindMap *, Node **, Node *))0x0048DC00)
#define ORIG_48E0F0_EraseSubtree ((void (CC_THISCALL *)(CSupplyKindMap *, Node *))0x0048E0F0)
#define ORIG_48E130_Init        ((void (CC_THISCALL *)(CSupplyKindMap *))0x0048E130)
#define ORIG_48E1E0_Increment   ((void (CC_THISCALL *)(Node **))0x0048E1E0)
#define ORIG_48E680_CopySubtree ((Node *(CC_THISCALL *)(CSupplyKindMap *, Node *, Node *))0x0048E680)
#define ORIG_48E710_InsertAt    ((Node **(CC_THISCALL *)(CSupplyKindMap *, Node **, Node *, Node *, const SupplyKindEntry *))0x0048E710)
#define ORIG_48EA90_NewNode     ((Node *(CC_THISCALL *)(CSupplyKindMap *, Node *, int))0x0048EA90)
#define ORIG_48EAC0_Decrement   ((void (CC_THISCALL *)(Node **))0x0048EAC0)
#define ORIG_48ED40_CopyEntry   ((void (CC_CDECL *)(SupplyKindEntry *, const SupplyKindEntry *))0x0048ED40)

/* erase every element and leave the header empty: the inlined clear of 0x48C6F0 and 0x48CC80 */
void Clear(CSupplyKindMap &self)
{
    msvc6::Tree<Node> &tree = self.map;
    if (tree.size != 0) {
        Node *node = tree.head->parent;
        while (node != SupplyKindMapNil::Node()) {
            ORIG_48E0F0_EraseSubtree(&self, node->right);
            Node *left = node->left;
            game_delete(node);
            node = left;
        }
        tree.head->parent = SupplyKindMapNil::Node();
        tree.size = 0;
        tree.head->left = tree.head;
        tree.head->right = tree.head;
    } else {
        Node *cur = tree.head->left;
        while (cur != tree.head) {
            Node *old = cur;
            ORIG_48E1E0_Increment(&cur);
            Node *next;
            ORIG_48DC00_EraseNode(&self, &next, old);
        }
    }
}

}

/* 0x48CC50 */
CSupplyKindMap *CSupplyKindMap::Construct(const uint8_t *alloc, uint8_t multi, const uint8_t *compare)
{
    map.compare = *compare;
    map.multi = multi;
    map.alloc = *alloc;
    ORIG_48E130_Init(this);
    return this;
}

void CSupplyKindMap::InitHeader()
{
    Node *spare = util::NewBytes<Node>(sizeof(Node));
    spare->parent = NULL;
    spare->color = 1;

    char lock[4];
    MSVCP60_Lockit_ctor(lock);
    if (SupplyKindMapNil::Node() == NULL) {
        SupplyKindMapNil::Node() = spare;
        spare->left = NULL;
        spare->right = NULL;
        spare = NULL;
    }
    SupplyKindMapNil::Refs()++;
    MSVCP60_Lockit_dtor(lock);
    if (spare != NULL)
        game_delete(spare);

    Node *nil = SupplyKindMapNil::Node();
    Node *head = util::NewBytes<Node>(sizeof(Node));
    head->parent = nil;
    head->color = 0;
    map.head = head;
    map.size = 0;
    head->left = head;
    head->right = head;
}

void CSupplyKindMap::CopyElements(const CSupplyKindMap &source)
{
    Node *tail = map.head;
    Node *root = source.map.head->parent;
    for (Node *from = source.map.head->parent; from != SupplyKindMapNil::Node(); from = from->left) {
        Node *copy = ORIG_48EA90_NewNode(this, tail, from->color);
        if (root == from)
            root = copy;
        copy->right = ORIG_48E680_CopySubtree(this, from->right, copy);
        ORIG_48ED40_CopyEntry(&copy->value, &from->value);
        tail->left = copy;
        tail = copy;
    }
    tail->left = SupplyKindMapNil::Node();
    map.head->parent = root;
    map.size = source.map.size;

    if (root != SupplyKindMapNil::Node()) {
        Node *first = root;
        while (first->left != SupplyKindMapNil::Node())
            first = first->left;
        map.head->left = first;
        Node *last = root;
        while (last->right != SupplyKindMapNil::Node())
            last = last->right;
        map.head->right = last;
    } else {
        map.head->left = map.head;
        map.head->right = map.head;
    }
}

/* 0x48C520 */
CSupplyKindMap *CSupplyKindMap::ConstructUnique(const uint8_t *alloc, const uint8_t *compare)
{
    map.compare = *compare;
    map.alloc = *alloc;
    map.multi = 0;
    InitHeader();
    return this;
}

/* 0x48CB60 */
SupplyInsertResult<SupplyKindNode> *CSupplyKindMap::Insert(SupplyInsertResult<SupplyKindNode> *result,
                                                           const SupplyKindEntry *entry)
{
    Node *head = map.head;
    Node *parent = head;
    Node *node = head->parent;
    bool less = true;
    while (node != SupplyKindMapNil::Node()) {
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
                mayExist = false;                  /* 0x48CBD4: before the first element */
            else
                ORIG_48EAC0_Decrement(&previous);
        }
        if (mayExist && previous->value.kind >= entry->kind) {   /* 0x48CC0F: jge */
            result->node = previous;
            result->inserted = 0;
            return result;
        }
    }
    result->node = *ORIG_48E710_InsertAt(this, &slot, node, parent, entry);
    result->inserted = 1;
    return result;
}

/* 0x48C5D0: insert(value_type(kind, 0)) inlined */
int *CSupplyKindMap::At(const int *kind)
{
    SupplyKindEntry entry = {*kind, 0};
    SupplyInsertResult<Node> result;
    return &Insert(&result, &entry)->node->value.priority;
}

/* 0x48CC80 */
CSupplyKindMap *CSupplyKindMap::Assign(const CSupplyKindMap *source)
{
    if (this != source) {
        Clear(*this);
        map.alloc = source->map.alloc;
        CopyElements(*source);
    }
    return this;
}

/* 0x48C6F0 */
void CSupplyKindMap::Destroy()
{
    Clear(*this);
    game_delete(map.head);
    map.head = NULL;
    map.size = 0;

    char lock[4];
    MSVCP60_Lockit_ctor(lock);
    Node *nilToFree = NULL;
    if (--SupplyKindMapNil::Refs() == 0) {
        nilToFree = SupplyKindMapNil::Node();
        SupplyKindMapNil::Node() = NULL;
    }
    MSVCP60_Lockit_dtor(lock);
    if (nilToFree != NULL)
        game_delete(nilToFree);
}

}

using game::ecosector::supply::CSupplyKindMap;
using game::ecosector::supply::SupplyInsertResult;
using game::ecosector::supply::SupplyKindEntry;
using game::ecosector::supply::SupplyKindNode;

void CC_FASTCALL S4R_CSupplyKindMap_Destroy(void *self)
{
    static_cast<CSupplyKindMap *>(self)->Destroy();
}

CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_Construct(CSupplyKindMap *self, const uint8_t *alloc, uint32_t multi, const uint8_t *compare)
{
    return self->Construct(alloc, (uint8_t)multi, compare);
}

CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_ConstructUnique(CSupplyKindMap *self, const uint8_t *alloc, const uint8_t *compare)
{
    return self->ConstructUnique(alloc, compare);
}

SupplyInsertResult<SupplyKindNode> *CC_THISCALL S4R_CSupplyKindMap_Insert(CSupplyKindMap *self, SupplyInsertResult<SupplyKindNode> *result,
                                                                          const SupplyKindEntry *entry)
{
    return self->Insert(result, entry);
}

int *CC_THISCALL S4R_CSupplyKindMap_At(CSupplyKindMap *self, const int *kind)
{
    return self->At(kind);
}

CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_Assign(CSupplyKindMap *self, const CSupplyKindMap *source)
{
    return self->Assign(source);
}
