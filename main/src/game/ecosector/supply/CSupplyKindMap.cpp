/**
 * @file CSupplyKindMap.cpp
 * @brief CSupplyKindMap (CSupplyKindMap.hpp, guess: the std::map<int, int> of the supply priorities, MSVC6 _Tree layout, nil 0x779864)
 * @details
 *   Hooks: `Construct` (0x48CC50), `ConstructUnique` (0x48C520), `Destroy` (0x48C6F0), `Insert` (0x48CB60), `At` (0x48C5D0, `operator[]`), `Assign` (0x48CC80, `operator=`). Ported tree internals: NewNode (0x48EA90), EraseSubtree (0x48E0F0), CopySubtree (0x48E680), IncrementNode (0x48E1E0), DecrementNode (0x48EAC0); InitHeader is 0x48E130 and CopyElements is 0x48E000. Boundary, original: the tree internals 0x48DC00, 0x48E710, 0x48ED40.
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
#define ORIG_48E710_InsertAt    ((Node **(CC_THISCALL *)(CSupplyKindMap *, Node **, Node *, Node *, const SupplyKindEntry *))0x0048E710)

/* erase every element and leave the header empty: the inlined clear of 0x48C6F0 and 0x48CC80 */
void Clear(CSupplyKindMap &self)
{
    msvc6::Tree<Node> &tree = self.map;
    if (tree.size != 0) {
        Node *node = tree.head->parent;
        while (node != SupplyKindMapNil::Node()) {
            self.EraseSubtree(node->right);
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
            CSupplyKindMap::IncrementNode(&cur);
            Node *next;
            ORIG_48DC00_EraseNode(&self, &next, old);
        }
    }
}

}

/* 0x48EA90 (stdcall, ret 8; the ecx it is given is not read): operator new of 0x18 bytes, then parent (+4) and colour (+0x14) */
SupplyKindNode *CSupplyKindMap::NewNode(SupplyKindNode *parent, int color)
{
    Node *node = util::NewBytes<Node>(sizeof(Node));
    node->parent = parent;
    node->color = color;
    return node;
}

/* 0x48E0F0 (thiscall, one stack argument; ret 4) */
void CSupplyKindMap::EraseSubtree(Node *node)
{
    while (node != SupplyKindMapNil::Node()) {
        EraseSubtree(node->right);
        Node *left = node->left;
        game_delete(node);
        node = left;
    }
}

/* 0x48E680 (thiscall, two stack arguments; ret 8). The original links the new nodes through their left fields, starting at
   parent (the first new node is parent->left), and writes the nil into the last one's left field. The root check of the original
   (its first iteration, when from is src) is the `from == src` test: the returned copy is the first node created. */
SupplyKindNode *CSupplyKindMap::CopySubtree(Node *src, Node *parent)
{
    Node *nil = SupplyKindMapNil::Node();
    if (src == nil) {
        parent->left = nil;
        return src;
    }

    Node *result = src;
    Node *prev = parent;
    Node *from = src;
    do {
        Node *copy = NewNode(prev, from->color);
        if (from == src)
            result = copy;
        copy->right = CopySubtree(from->right, copy);
        copy->value.kind = from->value.kind;          /* the two dwords of the entry, copied as the original does */
        copy->value.priority = from->value.priority;
        prev->left = copy;
        from = from->left;
        prev = copy;
    } while (from != nil);
    prev->left = nil;
    return result;
}

/* 0x48E1E0 (thiscall, the iterator's address in ecx; ret 0): the successor of *it: the leftmost node of the right subtree, or the
   nearest ancestor of which the node is in the left subtree (the header node is the ancestor of the root) */
void CSupplyKindMap::IncrementNode(Node **it)
{
    Node *nil = SupplyKindMapNil::Node();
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

/* 0x48EAC0 (thiscall, the iterator's address in ecx; ret 0): the predecessor of *it. A red header (colour 0) whose parent's parent is
   the node itself gives its right field (the last element). */
void CSupplyKindMap::DecrementNode(Node **it)
{
    Node *nil = SupplyKindMapNil::Node();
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

/* 0x48CC50 */
CSupplyKindMap *CSupplyKindMap::Construct(const uint8_t *alloc, uint8_t multi, const uint8_t *compare)
{
    map.compare = *compare;
    map.multi = multi;
    map.alloc = *alloc;
    InitHeader();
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
        Node *copy = NewNode(tail, from->color);
        if (root == from)
            root = copy;
        copy->right = CopySubtree(from->right, copy);
        SupplyKindEntry::CopyEntry(&copy->value, &from->value);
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
                DecrementNode(&previous);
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

game::ecosector::supply::SupplyKindNode *CC_STDCALL S4R_CSupplyKindMap_NewNode(game::ecosector::supply::SupplyKindNode *parent, int color)
{
    return game::ecosector::supply::CSupplyKindMap::NewNode(parent, color);
}

void CC_THISCALL S4R_CSupplyKindMap_EraseSubtree(game::ecosector::supply::CSupplyKindMap *self, game::ecosector::supply::SupplyKindNode *node)
{
    self->EraseSubtree(node);
}

game::ecosector::supply::SupplyKindNode *CC_THISCALL S4R_CSupplyKindMap_CopySubtree(game::ecosector::supply::CSupplyKindMap *self, game::ecosector::supply::SupplyKindNode *src, game::ecosector::supply::SupplyKindNode *parent)
{
    return self->CopySubtree(src, parent);
}

void CC_FASTCALL S4R_CSupplyKindMap_IncrementNode(game::ecosector::supply::SupplyKindNode **it)
{
    game::ecosector::supply::CSupplyKindMap::IncrementNode(it);
}

void CC_FASTCALL S4R_CSupplyKindMap_DecrementNode(game::ecosector::supply::SupplyKindNode **it)
{
    game::ecosector::supply::CSupplyKindMap::DecrementNode(it);
}
