/**
 * @file CSupplyKindMap.cpp
 * @brief CSupplyKindMap (CSupplyKindMap.hpp, guess: the std::map<int, int> of the supply priorities, MSVC6 _Tree layout, nil 0x779864)
 * @details
 *   Hooks: `Construct` (0x48CC50), `ConstructUnique` (0x48C520), `Destroy` (0x48C6F0), `Insert` (0x48CB60), `At` (0x48C5D0, `operator[]`), `Assign` (0x48CC80, `operator=`). Ported tree internals: NewNode (0x48EA90), EraseSubtree (0x48E0F0), CopySubtree (0x48E680), IncrementNode (0x48E1E0), DecrementNode (0x48EAC0); InitHeader is 0x48E130 and CopyElements is 0x48E000. Ported here too: `InsertAt` (0x48E710) and `Erase` (0x48DC00, the erase at an iterator); the element copy is SupplyKindEntry::CopyEntry (0x48ED40, rebuilt).
 */

/*
 * Bug of the original kept: in Destroy the check after the size test compares eax with ecx, which hold the same value
 * (0x48C70D), so its jump to the empty-tree branch is never taken (see BUGS.md). Assign has the same check (0x48CCA7).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/GameHeap.hpp"
#include "game/ecosector/supply/CSupplyKindMap.hpp"
#include "game/ecosector/supply/SupplyKindMapNil.hpp"
#include "msvc6/ContainerLock.hpp"

namespace game::ecosector::supply {

namespace {

/* the tree internals of the map, still original */
typedef SupplyKindNode Node;

/* the left rotation around x of the insert fixup (inlined in 0x48E710, the same code as CSupplyKindTable::RotateLeft): the right
   child y takes x's place under x's parent or the header, and x becomes y's left child */
void RotateLeftAt(msvc6::Tree<Node> &tree, Node *x)
{
    Node *nil = SupplyKindMapNil::Node();
    Node *y = x->right;
    x->right = y->left;
    if (y->left != nil)
        y->left->parent = x;
    y->parent = x->parent;
    if (x == tree.head->parent)
        tree.head->parent = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;
    y->left = x;
    x->parent = y;
}

/* the mirror of RotateLeftAt: x's left child y takes x's place, and x becomes y's right child */
void RotateRightAt(msvc6::Tree<Node> &tree, Node *x)
{
    Node *nil = SupplyKindMapNil::Node();
    Node *y = x->left;
    x->left = y->right;
    if (y->right != nil)
        y->right->parent = x;
    y->parent = x->parent;
    if (x == tree.head->parent)
        tree.head->parent = y;
    else if (x == x->parent->right)
        x->parent->right = y;
    else
        x->parent->left = y;
    y->right = x;
    x->parent = y;
}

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
            self.Erase(&next, old);
        }
    }
}

}

/* 0x48E710 (thiscall, four stack arguments: out, node, parent, entry; ret 0x10; eax = out): the _Tree insert at a position, the
   map's copy of CSupplyKindTable::InsertAt: a red 0x18-byte node with nil children and a copy of the entry (SupplyKindEntry::CopyEntry,
   0x48ED40), the size grows by one, the node goes under parent as CSupplyKindTable::InsertAt places it, then the fixup runs inline
   and *out receives the new node. The original's frame is not reproduced: nothing in it throws. */
SupplyKindNode **CSupplyKindMap::InsertAt(Node **out, Node *node, Node *parent, const SupplyKindEntry *entry)
{
    Node *const nil = SupplyKindMapNil::Node();
    Node *const head = map.head;

    Node *newNode = util::NewBytes<Node>(sizeof(Node));
    newNode->parent = parent;
    newNode->color = 0;
    newNode->left = nil;
    newNode->right = nil;
    SupplyKindEntry::CopyEntry(&newNode->value, entry);
    map.size += 1;

    if (parent == head || node != nil || entry->kind < parent->value.kind) {
        /* 0x48E784: the left child */
        parent->left = newNode;
        if (parent == head) {
            /* 0x48E78D: the first node: the root and the rightmost */
            head->parent = newNode;
            head->right = newNode;
        } else if (parent == head->left) {
            head->left = newNode;
        }
    } else {
        /* 0x48E774: the right child; the head's rightmost follows it */
        parent->right = newNode;
        if (parent == head->right)
            head->right = newNode;
    }

    /* 0x48E79E: the fixup, the same loop as in the table's insert */
    Node *x = newNode;
    while (x != head->parent) {
        Node *const p = x->parent;
        if (p->color != 0)
            break;
        Node *const g = p->parent;
        if (p == g->left) {
            Node *const uncle = g->right;
            if (uncle->color == 0) {
                /* 0x48E7DA: red uncle */
                p->color = 1;
                uncle->color = 1;
                g->color = 0;
                x = g;
            } else {
                /* 0x48E7EE: black uncle; the inner child is rotated outward first */
                if (x == p->right) {
                    x = p;
                    RotateLeftAt(map, x);
                }
                x->parent->color = 1;
                x->parent->parent->color = 0;
                RotateRightAt(map, x->parent->parent);
            }
        } else {
            /* 0x48E894: p is the right child of g */
            Node *const uncle = g->left;
            if (uncle->color == 0) {
                p->color = 1;
                uncle->color = 1;
                g->color = 0;
                x = g;
            } else {
                /* 0x48E8B8: black uncle */
                if (x == p->left) {
                    x = p;
                    RotateRightAt(map, x);
                }
                x->parent->color = 1;
                x->parent->parent->color = 0;
                RotateLeftAt(map, x->parent->parent);
            }
        }
    }
    head->parent->color = 1;    /* 0x48E95B: the root is black */

    *out = newNode;
    return out;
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

/* 0x48DC00 (thiscall, two stack arguments: the result slot out and the node z; ret 8; eax = out): the _Tree erase at an iterator, with the
   red-black fixup. *out receives the successor of z, taken before the erase. A node with two children gives its place to its in-order
   successor y and swaps colours with it, so the colour that leaves the tree is the one y had. The fixup runs when that colour is black.
   Then z is freed and the size drops by one. The values are plain ints, so nothing is destroyed; the lock is the one of the original. */
SupplyKindNode **CSupplyKindMap::Erase(Node **out, Node *z)
{
    Node *const nil = SupplyKindMapNil::Node();
    Node *const head = map.head;

    Node *next = z;
    IncrementNode(&next);

    /* y is the node that leaves its place, x the child that takes it over */
    Node *y = z;
    Node *x;
    if (z->left == nil) {
        x = z->right;
    } else if (z->right == nil) {
        x = z->left;
    } else {
        y = z->right;
        while (y->left != nil)
            y = y->left;
        x = y->right;
    }

    msvc6::ContainerLock::Enter();

    if (y != z) {
        /* 0x48DC61: two children, y (the leftmost of z's right subtree) takes z's place */
        z->left->parent = y;
        y->left = z->left;
        if (y != z->right) {
            x->parent = y->parent;
            y->parent->left = x;
            y->right = z->right;
            z->right->parent = y;
        } else {
            x->parent = y;
        }
        y->parent = z->parent;
        if (head->parent == z)
            head->parent = y;
        else if (z->parent->left == z)
            z->parent->left = y;
        else
            z->parent->right = y;
        /* the colours of y and z are swapped: z now carries the colour that leaves the tree */
        const int color = y->color;
        y->color = z->color;
        z->color = color;
    } else {
        /* 0x48DCC6: z has at most one child x, which takes z's place */
        x->parent = z->parent;
        if (head->parent == z)
            head->parent = x;
        else if (z->parent->left == z)
            z->parent->left = x;
        else
            z->parent->right = x;

        if (head->left == z) {
            /* 0x48DCF2: z was the leftmost: the new leftmost is z's parent, or the leftmost of its only child */
            if (z->right == nil) {
                head->left = z->parent;
            } else {
                Node *n = x;
                while (n->left != nil)
                    n = n->left;
                head->left = n;
            }
        }
        if (head->right == z) {
            /* 0x48DD26: z was the rightmost: the new rightmost is z's parent, or the rightmost of its only child */
            if (z->left == nil) {
                head->right = z->parent;
            } else {
                Node *n = x;
                while (n->right != nil)
                    n = n->right;
                head->right = n;
            }
        }
    }

    /* 0x48DD55: the fixup, when the colour that left the tree was black (1) */
    if (z->color == 1) {
        while (x != head->parent && x->color == 1) {
            Node *const p = x->parent;
            if (x == p->left) {
                Node *w = p->right;
                if (w->color == 0) {
                    /* 0x48DD8D: red sibling: rotate it up */
                    w->color = 1;
                    p->color = 0;
                    RotateLeftAt(map, p);
                    w = p->right;
                }
                if (w->left->color == 1 && w->right->color == 1) {
                    /* 0x48DE5D: both nephews black */
                    w->color = 0;
                    x = p;
                } else {
                    if (w->right->color == 1) {
                        /* 0x48DE7C: the far nephew black: rotate the near one outward */
                        w->left->color = 1;
                        w->color = 0;
                        RotateRightAt(map, w);
                        w = p->right;
                    }
                    /* 0x48DEC7: the far nephew red */
                    w->color = p->color;
                    p->color = 1;
                    w->right->color = 1;
                    RotateLeftAt(map, p);
                    break;
                }
            } else {
                /* 0x48DDF3: x is the right child, the mirror of the case above */
                Node *w = p->left;
                if (w->color == 0) {
                    w->color = 1;
                    p->color = 0;
                    RotateRightAt(map, p);
                    w = p->left;
                }
                if (w->right->color == 1 && w->left->color == 1) {
                    w->color = 0;
                    x = p;
                } else {
                    if (w->left->color == 1) {
                        /* 0x48DF2D: the far nephew black: rotate the near one outward */
                        w->right->color = 1;
                        w->color = 0;
                        RotateLeftAt(map, w);
                        w = p->left;
                    }
                    /* 0x48DF76: the far nephew red */
                    w->color = p->color;
                    p->color = 1;
                    w->left->color = 1;
                    RotateRightAt(map, p);
                    break;
                }
            }
        }
        x->color = 1;   /* 0x48DFCA */
    }

    msvc6::ContainerLock::Leave();
    game_delete(z);
    map.size -= 1;

    *out = next;
    return out;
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

    msvc6::ContainerLock::Enter();
    if (SupplyKindMapNil::Node() == NULL) {
        SupplyKindMapNil::Node() = spare;
        spare->left = NULL;
        spare->right = NULL;
        spare = NULL;
    }
    SupplyKindMapNil::Refs()++;
    msvc6::ContainerLock::Leave();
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
    result->node = *InsertAt(&slot, node, parent, entry);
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

    msvc6::ContainerLock::Enter();
    Node *nilToFree = NULL;
    if (--SupplyKindMapNil::Refs() == 0) {
        nilToFree = SupplyKindMapNil::Node();
        SupplyKindMapNil::Node() = NULL;
    }
    msvc6::ContainerLock::Leave();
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

SupplyKindNode **CC_THISCALL S4R_CSupplyKindMap_InsertAt(CSupplyKindMap *self, SupplyKindNode **out, SupplyKindNode *node,
                                                         SupplyKindNode *parent, const SupplyKindEntry *entry)
{
    SupplyKindNode **r = self->InsertAt(out, node, parent, entry);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x48DC00 (thiscall, two stack arguments; ret 8; eax = out): the hook of CSupplyKindMap::Erase */
SupplyKindNode **CC_THISCALL S4R_CSupplyKindMap_Erase(CSupplyKindMap *self, SupplyKindNode **out, SupplyKindNode *node)
{
    SupplyKindNode **r = self->Erase(out, node);
    S4R_NO_TAIL_JUMP();
    return r;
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

/* 0x48EA10 (cdecl, ret 0): CSupplyKindMap::Leftmost, the walk to the left until the left child is the nil sentinel */
game::ecosector::supply::SupplyKindNode *game::ecosector::supply::CSupplyKindMap::Leftmost(SupplyKindNode *node)
{
    SupplyKindNode *nil = SupplyKindMapNil::Node();
    while (node->left != nil)
        node = node->left;
    return node;
}

/* 0x48E9B0 (thiscall, ret 4): CSupplyKindMap::RotateLeft. eax is y, the right child that takes x's place */
game::ecosector::supply::SupplyKindNode *game::ecosector::supply::CSupplyKindMap::RotateLeft(SupplyKindNode *x)
{
    SupplyKindNode *y = x->right;
    RotateLeftAt(map, x);
    return y;
}

/* 0x48EA30 (thiscall, ret 4): CSupplyKindMap::RotateRight. eax is y, the left child that takes x's place */
game::ecosector::supply::SupplyKindNode *game::ecosector::supply::CSupplyKindMap::RotateRight(SupplyKindNode *x)
{
    SupplyKindNode *y = x->left;
    RotateRightAt(map, x);
    return y;
}

game::ecosector::supply::SupplyKindNode *CC_CDECL S4R_CSupplyKindMap_Leftmost(game::ecosector::supply::SupplyKindNode *node)
{
    game::ecosector::supply::SupplyKindNode *r = game::ecosector::supply::CSupplyKindMap::Leftmost(node);
    S4R_NO_TAIL_JUMP();
    return r;
}

game::ecosector::supply::SupplyKindNode *CC_THISCALL S4R_CSupplyKindMap_RotateLeft(game::ecosector::supply::CSupplyKindMap *self,
                                                                                   game::ecosector::supply::SupplyKindNode *x)
{
    game::ecosector::supply::SupplyKindNode *r = self->RotateLeft(x);
    S4R_NO_TAIL_JUMP();
    return r;
}

game::ecosector::supply::SupplyKindNode *CC_THISCALL S4R_CSupplyKindMap_RotateRight(game::ecosector::supply::CSupplyKindMap *self,
                                                                                    game::ecosector::supply::SupplyKindNode *x)
{
    game::ecosector::supply::SupplyKindNode *r = self->RotateRight(x);
    S4R_NO_TAIL_JUMP();
    return r;
}
