/* msvc6_map.h - std::map<K, V> and std::set<T> as VC6 lays them out (the _Tree of VC6's <xtree>)
 *
 * The tree object (0x10 bytes) of a map or set, at offset 0 of the object that holds it:
 *   +0x00 _Compare (1 byte), +0x01 _Alloc (1 byte), padded to 4
 *   +0x04 _Head    the header node (a TreeNode); its parent is the root, its left the first element, its right the last
 *   +0x08 _Multi   1 for a multimap / multiset, else 0 (1 byte, padded)
 *   +0x0C _Size    the element count
 *
 * A tree node is 0x10 bytes of links (left, parent, right, and 4 bytes of padding) followed by the element and the colour:
 *   +0x00 left, +0x04 parent, +0x08 right, +0x10 the element (pair<const K, V> of a map), then the colour (int) after it;
 *   1 is black, 0 is red. The node of the element type V has size 0x14 + sizeof(V) (rounded up to 4).
 *
 * Every tree of one element type shares one nil node (the sentinel of its leaves), which is reference counted under
 * std::_Lockit (MSVCP60_Lockit_ctor / dtor in msvc6.h). The nil node and its count live at fixed addresses per element
 * type, so a map names them through a policy type (see TreeNil below).
 *
 * Maps whose element type is not known yet use TreeNode<Opaque<N>>: the element is N bytes of unknown content.
 */
#ifndef S4R_MSVC6_MAP_H
#define S4R_MSVC6_MAP_H

#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "msvc6_runtime.hpp"

namespace msvc6 {

/* N bytes of an element whose type is not known (or not needed): the node layout does not depend on the content */
template <unsigned N> struct Opaque {
    unsigned char bytes[N];
};

template <class V> struct TreeNode {
    TreeNode *left;     /* +0x00 */
    TreeNode *parent;   /* +0x04 */
    TreeNode *right;    /* +0x08 */
    unsigned char pad0C[4];
    V         value;    /* +0x10 */
    /* int color;  at +0x10 + sizeof(V): 1 black, 0 red (not a member, its offset depends on V) */
};

/* the colour of a node of element type V, after the element (1: black) */
template <class V> int &TreeColor(TreeNode<V> *node)
{
    return *(int *)((unsigned char *)node + 0x10 + sizeof(V));
}

/* The nil node of one element type: its address and its reference count are fixed in the game's data. A policy is a
 * struct with two static functions, for example
 *     struct ConfigNil { static TreeNode<Opaque<0x10>> *&Node() { return GAME_VAR(TreeNode<Opaque<0x10>> *, 0x00779884); }
 *                        static int &Refs() { return GAME_VAR(int, 0x00779880); } };
 */

/* The tree object of a map or set whose nodes are Node (TreeNode<V> for the element V). */
template <class Node> struct Tree {
    uint8_t  compare;  /* +0x00: _Compare, not read by the rebuilt code */
    uint8_t  alloc;    /* +0x01: _Alloc */
    uint8_t  pad2[2];
    Node    *head;     /* +0x04: _Head, the header node */
    uint8_t  multi;    /* +0x08: _Multi */
    uint8_t  pad9[3];
    unsigned size;     /* +0x0C: _Size */
};

static_assert(sizeof(Tree<TreeNode<Opaque<0x10>>>) == 0x10, "msvc6::Tree is 0x10 bytes");
static_assert(offsetof(Tree<TreeNode<Opaque<0x10>>>, head) == 0x04, "Tree::head");
static_assert(offsetof(Tree<TreeNode<Opaque<0x10>>>, multi) == 0x08, "Tree::multi");
static_assert(offsetof(Tree<TreeNode<Opaque<0x10>>>, size) == 0x0C, "Tree::size");

static_assert(offsetof(TreeNode<Opaque<0x10>>, left) == 0x00, "TreeNode::left");
static_assert(offsetof(TreeNode<Opaque<0x10>>, parent) == 0x04, "TreeNode::parent");
static_assert(offsetof(TreeNode<Opaque<0x10>>, right) == 0x08, "TreeNode::right");
static_assert(offsetof(TreeNode<Opaque<0x10>>, value) == 0x10, "TreeNode::value");

/* _Tree::_Erase(x): deletes the subtree of x. The elements are not destroyed (they are plain data). */
template <class Node> void TreeEraseSubtree(Node *x, const Node *nil)
{
    for (Node *y = x; y != nil; x = y) {
        TreeEraseSubtree(y->right, nil);
        y = y->left;
        OperatorDelete(x);
    }
}

/* _Tree::~_Tree of a tree with plain elements (0x408650, 0x40BFA0): the nodes, the header node, then this tree's
   reference to the shared nil node, which the last one deletes */
template <class Node> void TreeDestroy(Tree<Node> &tree, Node *&nil, int &nilReferences)
{
    if (tree.size != 0) {
        TreeEraseSubtree(tree.head->parent, nil);
        tree.head->parent = nil;
        tree.size = 0;
        tree.head->left = tree.head;
        tree.head->right = tree.head;
    }
    OperatorDelete(tree.head);
    tree.head = nullptr;
    tree.size = 0;
    Node *unused = nullptr;
    {
        uint8_t lock[4];
        msvcp_lockit_ctor(lock);
        if (--nilReferences == 0) {
            unused = nil;
            nil = nullptr;
        }
        msvcp_lockit_dtor(lock);
    }
    if (unused)
        OperatorDelete(unused);
}

/* _Tree::_Decrement (VC6 xtree), as in 0x595120 and CSupplyKindMap::DecrementNode: *it moves to the in-order predecessor.
 * nil is the shared nil node of the tree. The colour is read after the element (see TreeColor). */
template <class V> void TreeDecrementNode(TreeNode<V> **it, const TreeNode<V> *nil)
{
    TreeNode<V> *cur = *it;
    if (TreeColor(cur) == 0 && cur->parent->parent == cur) {
        *it = cur->right;
        return;
    }
    if (cur->left != nil) {
        TreeNode<V> *x = cur->left;
        while (x->right != nil)
            x = x->right;
        *it = x;
        return;
    }
    TreeNode<V> *p = cur->parent;
    if (cur == p->left) {
        do {
            *it = p;
            p = p->parent;
        } while (*it == p->left);
    }
    *it = p;
}

}

/* 0x595120 (thiscall, the iterator in ecx, no argument, plain ret): _Tree::_Decrement of the tree whose element is 0x10 bytes
 * (its nil is the pointer stored at 0x00A32B64; the owner of that tree is not known yet). Defined in msvc6_map.cpp. */
void CC_THISCALL S4R_TreeOpaque16_DecrementNode(msvc6::TreeNode<msvc6::Opaque<0x10>> **it);

#endif
