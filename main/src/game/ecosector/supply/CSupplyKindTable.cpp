/**
 * @file CSupplyKindTable.cpp
 * @brief CSupplyKindTable (CSupplyKindTable.hpp, guess: the std::map<int, map<int, int>> of CBuildingSupplyPriority)
 * @details
 *   `Insert` (0x48C8C0, hook) and `At` (0x48C370, `operator[]`, hook). Ported tree internals: IncrementNode (0x48E240), DecrementNode (0x48EB20), NewNode (0x48E630), RotateLeft (0x48E550), RotateRight (0x48E5D0), EraseSubtree (0x48D8D0); the value's destructor is SupplyKindTableEntry::DeletingDestructor (0x48ED60) and its copy is SupplyKindTableEntry::CopyEntry (0x48EB80). The new header and the copy of a map are CSupplyKindMap::InitHeader (0x48E130) and CopyElements (0x48E000). Ported here too: 0x48D080 (the second copy of insert, called by `At`), 0x48E2B0 (`InsertAt`, the insert at a position), 0x48D2C0 (`Erase`, the erase at a position) and 0x49E120 (the table's destructor).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/GameHeap.hpp"
#include "game/ecosector/supply/CSupplyKindTable.hpp"
#include "game/ecosector/supply/SupplyKindTableNil.hpp"
#include "game/persistence/PersistenceMapNil.hpp"
#include "msvc6/ContainerLock.hpp"

namespace game::ecosector::supply {

namespace {

/* tree internals, still original */
typedef SupplyKindTableNode Node;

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
    result->node = *InsertAt(&slot, node, parent, entry);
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

/* 0x48E2B0 (thiscall, four stack arguments: out, node, parent, entry; ret 0x10; eax = out): the _Tree insert at a position.
   The new node is red (colour 0), its left and right are nil, its value is a copy of the entry (SupplyKindTableEntry::CopyEntry,
   0x48EB80), and the size grows by one. It goes under parent: the left child when parent is the header, when node is not nil
   or when the key is less than parent's; otherwise the right child. The head's left, right and root follow the placement. Then the
   red-black fixup runs inline (the same rotations as RotateLeft and RotateRight, in the original's order), the root is black,
   and *out receives the new node. The original's frame and its stack slots are not reproduced: nothing in it throws. */
SupplyKindTableNode **CSupplyKindTable::InsertAt(Node **out, Node *node, Node *parent, const SupplyKindTableEntry *entry)
{
    Node *const nil = SupplyKindTableNil::Node();
    Node *const head = map.head;

    Node *newNode = util::NewBytes<Node>(sizeof(Node));
    newNode->parent = parent;
    newNode->color = 0;
    newNode->left = nil;
    newNode->right = nil;
    SupplyKindTableEntry::CopyEntry(&newNode->value, entry);
    map.size += 1;

    if (parent == head || node != nil || entry->kind < parent->value.kind) {
        /* 0x48E324: the left child */
        parent->left = newNode;
        if (parent == head) {
            /* 0x48E32B: the first node: the root, the rightmost (and the leftmost, set by the placement) */
            head->parent = newNode;
            head->right = newNode;
        } else if (parent == head->left) {
            head->left = newNode;
        }
    } else {
        /* 0x48E314: the right child; the head's rightmost follows it */
        parent->right = newNode;
        if (parent == head->right)
            head->right = newNode;
    }

    /* 0x48E33E: the fixup. x is the new node; the loop runs while x is not the root and its parent is red */
    Node *x = newNode;
    while (x != head->parent) {
        Node *const p = x->parent;
        if (p->color != 0)
            break;
        Node *const g = p->parent;
        if (p == g->left) {
            Node *const uncle = g->right;
            if (uncle->color == 0) {
                /* 0x48E37A: red uncle: recolour, the grandparent becomes x */
                p->color = 1;
                uncle->color = 1;
                g->color = 0;
                x = g;
            } else {
                /* 0x48E38E: black uncle; the inner child is rotated outward first */
                if (x == p->right) {
                    x = p;
                    RotateLeft(x);
                }
                x->parent->color = 1;
                x->parent->parent->color = 0;
                RotateRight(x->parent->parent);
            }
        } else {
            /* 0x48E434: p is the right child of g */
            Node *const uncle = g->left;
            if (uncle->color == 0) {
                p->color = 1;
                uncle->color = 1;
                g->color = 0;
                x = g;
            } else {
                /* 0x48E458: black uncle */
                if (x == p->left) {
                    x = p;
                    RotateRight(x);
                }
                x->parent->color = 1;
                x->parent->parent->color = 0;
                RotateLeft(x->parent->parent);
            }
        }
    }
    head->parent->color = 1;    /* 0x48E4FB: the root is black */

    *out = newNode;
    return out;
}

/* 0x48E630 (stdcall, two stack arguments; ret 8; ecx is not read): operator new of 0x24 bytes, then parent (+4) and colour (+0x20) */
SupplyKindTableNode *CSupplyKindTable::NewNode(Node *parent, int color)
{
    Node *node = util::NewBytes<Node>(sizeof(Node));
    node->parent = parent;
    node->color = color;
    return node;
}

/* 0x48D8D0 (thiscall, one stack argument; ret 4): the right parts first, then the value (0x48C7D0), the node is freed, then the left child */
void CSupplyKindTable::EraseSubtree(Node *node)
{
    Node *nil = SupplyKindTableNil::Node();
    while (node != nil) {
        EraseSubtree(node->right);
        Node *left = node->left;
        node->value.DeletingDestructor(0);
        game_delete(node);
        node = left;
    }
}

/* 0x48E550 (thiscall, one stack argument; ret 4): x's right child y takes x's place; x becomes y's left child. The header's root
   or the parent's left or right field is repointed to y, as the original does (the root test comes first). */
void CSupplyKindTable::RotateLeft(Node *x)
{
    Node *nil = SupplyKindTableNil::Node();
    Node *y = x->right;
    x->right = y->left;
    if (y->left != nil)
        y->left->parent = x;
    y->parent = x->parent;
    Node *head = map.head;
    if (x == head->parent)
        head->parent = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;
    y->left = x;
    x->parent = y;
}

/* 0x48E5D0 (thiscall, one stack argument; ret 4): the mirror of RotateLeft: x's left child y takes x's place; x becomes y's right child */
void CSupplyKindTable::RotateRight(Node *x)
{
    Node *nil = SupplyKindTableNil::Node();
    Node *y = x->left;
    x->left = y->right;
    if (y->right != nil)
        y->right->parent = x;
    y->parent = x->parent;
    Node *head = map.head;
    if (x == head->parent)
        head->parent = y;
    else if (x == x->parent->right)
        x->parent->right = y;
    else
        x->parent->left = y;
    y->right = x;
    x->parent = y;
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
    InsertBalanced(&result, &entry);

    entry.priorities.Destroy();     /* the two inlined ~map of the temporaries */
    empty.Destroy();
    return &result.node->value.priorities;
}

/* 0x48D2C0 (thiscall, two stack arguments: the result slot out and the node z; ret 8; eax = out): the _Tree erase at an iterator. The
   rebalancing is the one of CSupplyKindMap::Erase (0x48DC00) with the colour at +0x20 and the table's rotations. *out receives the
   successor of z, taken before the erase. Once the lock is released, the value of z is destroyed (DeletingDestructor with 0: the nested
   map's Destroy, which is the inlined ~map of the original), then z is freed and the size drops by one. */
SupplyKindTableNode **CSupplyKindTable::Erase(Node **out, Node *z)
{
    Node *const nil = SupplyKindTableNil::Node();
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
        /* 0x48D321: two children, y (the leftmost of z's right subtree) takes z's place */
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
        /* 0x48D384: z has at most one child x, which takes z's place */
        x->parent = z->parent;
        if (head->parent == z)
            head->parent = x;
        else if (z->parent->left == z)
            z->parent->left = x;
        else
            z->parent->right = x;

        if (head->left == z) {
            /* the new leftmost: z's parent, or the leftmost of its only child */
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
            /* the new rightmost: z's parent, or the rightmost of its only child */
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

    /* 0x48D40E: the fixup, when the colour that left the tree was black (1) */
    if (z->color == 1) {
        while (x != head->parent && x->color == 1) {
            Node *const p = x->parent;
            if (x == p->left) {
                Node *w = p->right;
                if (w->color == 0) {
                    /* red sibling: rotate it up */
                    w->color = 1;
                    p->color = 0;
                    RotateLeft(p);
                    w = p->right;
                }
                if (w->left->color == 1 && w->right->color == 1) {
                    /* both nephews black */
                    w->color = 0;
                    x = p;
                } else {
                    if (w->right->color == 1) {
                        /* the far nephew black: rotate the near one outward */
                        w->left->color = 1;
                        w->color = 0;
                        RotateRight(w);
                        w = p->right;
                    }
                    /* the far nephew red */
                    w->color = p->color;
                    p->color = 1;
                    w->right->color = 1;
                    RotateLeft(p);
                    break;
                }
            } else {
                /* x is the right child: the mirror of the case above */
                Node *w = p->left;
                if (w->color == 0) {
                    w->color = 1;
                    p->color = 0;
                    RotateRight(p);
                    w = p->left;
                }
                if (w->right->color == 1 && w->left->color == 1) {
                    w->color = 0;
                    x = p;
                } else {
                    if (w->left->color == 1) {
                        /* the far nephew black: rotate the near one outward */
                        w->right->color = 1;
                        w->color = 0;
                        RotateLeft(w);
                        w = p->left;
                    }
                    /* the far nephew red */
                    w->color = p->color;
                    p->color = 1;
                    w->left->color = 1;
                    RotateRight(p);
                    break;
                }
            }
        }
        x->color = 1;
    }

    msvc6::ContainerLock::Leave();
    z->value.DeletingDestructor(0);   /* 0x48D6B4: the nested map, destroyed inline by the original */
    game_delete(z);
    map.size -= 1;

    *out = next;
    return out;
}

/* 0x49E120 (thiscall, no arguments; ret 0): the body of the table's destructor (the VC6 ~_Tree). With elements, the tree is erased from the
   root (each node: its right subtree through 0x48D8D0, its value through 0x48ED60 with 0, the node freed, then the left child). Without
   them (size 0) the nodes from the leftmost up to the head are erased one by one through 0x48D2C0. The head is freed, the table's head
   and size are cleared, and the shared nil is released under _Lockit when its count reaches 0. The SEH frame is not reproduced: nothing
   in the body throws. */
void CSupplyKindTable::Destroy()
{
    Node *const nil = SupplyKindTableNil::Node();
    Node *const head = map.head;
    Node *it = head->left;

    if (map.size != 0) {
        Node *x = head->parent;
        if (x != nil) {
            do {
                EraseSubtree(x->right);
                Node *const left = x->left;
                x->value.DeletingDestructor(0);
                game_delete(x);
                x = left;
            } while (x != nil);
        }
        head->parent = nil;
        map.size = 0;
        head->left = head;
        head->right = head;
    } else {
        while (it != head) {
            Node *const old = it;
            CSupplyKindTable::IncrementNode(&it);
            Node *out = nullptr;
            Erase(&out, old);
        }
    }

    game_delete(map.head);
    map.head = nullptr;
    map.size = 0;

    msvc6::ContainerLock::Enter();
    Node *nilToFree = nullptr;
    if (--game::persistence::PersistenceMapNil::Refs() == 0) {
        nilToFree = SupplyKindTableNil::Node();
        SupplyKindTableNil::Node() = nullptr;
    }
    msvc6::ContainerLock::Leave();
    if (nilToFree != nullptr)
        game_delete(nilToFree);
}

/* 0x48D080 (thiscall, the result and the entry as stack arguments; ret 8; eax = the result): the VC6 _Tree::insert of the table with
   the rebalancing inline. Multi (+8) skips the search for an equal key and inserts after the walk's last node; the unique case checks
   the predecessor and inserts through 0x48E2B0. The node's colour is set by 0x48E630 (not here). Not reproduced: nothing. */
SupplyInsertResult<SupplyKindTableNode> *CSupplyKindTable::InsertBalanced(SupplyInsertResult<SupplyKindTableNode> *result,
                                                                          const SupplyKindTableEntry *entry)
{
    Node *const nil = SupplyKindTableNil::Node();
    Node *const head = map.head;

    /* the walk from the root: parent is the last node visited, less the last comparison (1 for an empty tree) */
    Node *parent = head;
    bool less = true;
    for (Node *node = head->parent; node != nil;) {
        parent = node;
        less = entry->kind < node->value.kind;   /* setl: signed */
        node = less ? node->left : node->right;
    }

    if (map.multi) {
        /* 0x48D0C4: the node comes from 0x48E630 with the walk's parent and a zero; its children are nil, its value is the entry */
        Node *newNode = NewNode(parent, 0);
        newNode->left = nil;
        newNode->right = nil;
        SupplyKindTableEntry::CopyEntry(&newNode->value, entry);
        map.size += 1;

        if (parent == head || entry->kind < parent->value.kind) {
            /* 0x48D123: the new node is the left child of parent */
            parent->left = newNode;
            if (parent == head) {
                /* 0x48D130: the first node: it is the root, the rightmost and (already) the leftmost */
                head->parent = newNode;
                head->right = newNode;
            } else if (parent == head->left) {
                head->left = newNode;   /* 0x48D13F */
            }
        } else {
            /* 0x48D10F: the right child; the head's rightmost follows it */
            parent->right = newNode;
            if (parent == head->right)
                head->right = newNode;
        }

        /* the rebalancing: x is the new node, the loop runs while x is not the root and its parent is red (colour 0) */
        Node *x = newNode;
        while (x != head->parent) {
            Node *const p = x->parent;
            if (p->color != 0)
                break;
            Node *const g = p->parent;
            if (p == g->left) {
                Node *const uncle = g->right;
                if (uncle->color == 0) {
                    /* 0x48D176: red uncle, recolour, go up */
                    p->color = 1;
                    uncle->color = 1;
                    g->color = 0;
                    x = g;
                } else {
                    /* 0x48D195: black uncle, rotate */
                    if (x == p->right) {
                        x = p;
                        RotateLeft(x);
                    }
                    x->parent->color = 1;
                    x->parent->parent->color = 0;
                    RotateRight(x->parent->parent);
                }
            } else {
                /* 0x48D1C7: p is the right child of g */
                Node *const uncle = g->left;
                if (uncle->color == 0) {
                    p->color = 1;
                    uncle->color = 1;
                    g->color = 0;
                    x = g;
                } else {
                    /* 0x48D1E8: black uncle */
                    if (x == p->left) {
                        x = p;
                        RotateRight(x);
                    }
                    x->parent->color = 1;
                    x->parent->parent->color = 0;
                    RotateLeft(x->parent->parent);
                }
            }
        }
        head->parent->color = 1;   /* 0x48D223: the root is black */

        result->node = newNode;
        result->inserted = 1;
        return result;
    }

    /* the unique case: 0x48D242 */
    Node *it = parent;
    if (less) {
        if (parent == head->left) {
            /* 0x48D250: before the first element, no test */
            Node *slot = nullptr;
            Node *inserted = *InsertAt(&slot, nil, parent, entry);
            result->node = inserted;
            result->inserted = 1;
            return result;
        }
        CSupplyKindTable::DecrementNode(&it);   /* 0x48D273 */
    }

    /* 0x48D280: the predecessor (or the parent when not less) already has the key */
    if (it->value.kind >= entry->kind) {
        result->node = it;
        result->inserted = 0;
        return result;
    }
    Node *slot = nullptr;
    Node *inserted = *InsertAt(&slot, nil, parent, entry);
    result->node = inserted;
    result->inserted = 1;
    return result;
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

/* 0x49E120 (thiscall, ret 0): the hook of CSupplyKindTable::Destroy */
void CC_THISCALL S4R_CSupplyKindTable_Destroy(game::ecosector::supply::CSupplyKindTable *self)
{
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}

/* 0x48D080 (thiscall, ret 8; eax = result): the hook of CSupplyKindTable::InsertBalanced */
game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *CC_THISCALL S4R_CSupplyKindTable_InsertBalanced(
    game::ecosector::supply::CSupplyKindTable *self, game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *result,
    const game::ecosector::supply::SupplyKindTableEntry *entry)
{
    return self->InsertBalanced(result, entry);
}

/* 0x48E630 (stdcall, ret 8; eax = the node): the hook of CSupplyKindTable::NewNode */
game::ecosector::supply::SupplyKindTableNode *CC_STDCALL S4R_CSupplyKindTable_NewNode(game::ecosector::supply::SupplyKindTableNode *parent,
                                                                                      int color)
{
    game::ecosector::supply::SupplyKindTableNode *r = game::ecosector::supply::CSupplyKindTable::NewNode(parent, color);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x48D8D0 (thiscall, ret 4): the hook of CSupplyKindTable::EraseSubtree */
void CC_THISCALL S4R_CSupplyKindTable_EraseSubtree(game::ecosector::supply::CSupplyKindTable *self,
                                                   game::ecosector::supply::SupplyKindTableNode *node)
{
    self->EraseSubtree(node);
    S4R_NO_TAIL_JUMP();
}

/* 0x48E550 (thiscall, ret 4): the hook of CSupplyKindTable::RotateLeft */
void CC_THISCALL S4R_CSupplyKindTable_RotateLeft(game::ecosector::supply::CSupplyKindTable *self,
                                                 game::ecosector::supply::SupplyKindTableNode *x)
{
    self->RotateLeft(x);
    S4R_NO_TAIL_JUMP();
}

/* 0x48E2B0 (thiscall, ret 0x10; eax = out): the hook of CSupplyKindTable::InsertAt */
game::ecosector::supply::SupplyKindTableNode **CC_THISCALL S4R_CSupplyKindTable_InsertAt(game::ecosector::supply::CSupplyKindTable *self,
    game::ecosector::supply::SupplyKindTableNode **out, game::ecosector::supply::SupplyKindTableNode *node,
    game::ecosector::supply::SupplyKindTableNode *parent, const game::ecosector::supply::SupplyKindTableEntry *entry)
{
    game::ecosector::supply::SupplyKindTableNode **r = self->InsertAt(out, node, parent, entry);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x48D2C0 (thiscall, two stack arguments; ret 8; eax = out): the hook of CSupplyKindTable::Erase */
game::ecosector::supply::SupplyKindTableNode **CC_THISCALL S4R_CSupplyKindTable_Erase(game::ecosector::supply::CSupplyKindTable *self,
    game::ecosector::supply::SupplyKindTableNode **out, game::ecosector::supply::SupplyKindTableNode *node)
{
    game::ecosector::supply::SupplyKindTableNode **r = self->Erase(out, node);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x48E5D0 (thiscall, ret 4): the hook of CSupplyKindTable::RotateRight */
void CC_THISCALL S4R_CSupplyKindTable_RotateRight(game::ecosector::supply::CSupplyKindTable *self,
                                                  game::ecosector::supply::SupplyKindTableNode *x)
{
    self->RotateRight(x);
    S4R_NO_TAIL_JUMP();
}
