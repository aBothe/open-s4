/* msvc6_tree.h - the operations of VC6's std::_Tree (map and set) on the layout of msvc6_map.h
 *
 * The exe holds one compiled copy of each operation per element type; the copies differ only in the node layout, the key
 * comparison, the construction of the element and the address of the shared nil node. A policy type names these:
 *     using Node  = ...;                                  left, parent, right and the element
 *     using Value = ...;                                  what insert takes
 *     static Node *Nil();                                 the nil node of the element type
 *     static int &Color(Node *node);                      1 black, 0 red
 *     static bool Less(const Value &, const Node *);      key of the value < key of the node
 *     static bool Less(const Node *, const Value &);      key of the node < key of the value
 *     static void Construct(Node *node, const Value &);   the element of a new node
 * The order of the comparisons, stores and rotations is the original's (read at 0x405090, 0x405190, 0x405C90). */
#ifndef S4R_MSVC6_TREE_H
#define S4R_MSVC6_TREE_H

#include "msvc6_map.h"

namespace msvc6 {

/* _Tree::_Lrotate */
template <class P> void TreeRotateLeft(Tree<typename P::Node> &tree, typename P::Node *x)
{
    typename P::Node *y = x->right;
    x->right = y->left;
    if (y->left != P::Nil())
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

/* _Tree::_Rrotate */
template <class P> void TreeRotateRight(Tree<typename P::Node> &tree, typename P::Node *x)
{
    typename P::Node *y = x->left;
    x->left = y->right;
    if (y->right != P::Nil())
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

/* const_iterator::_Dec: *node moves to the in-order predecessor; from the header node to the last element */
template <class P> void TreePrevious(typename P::Node *&node)
{
    typename P::Node *current = node;
    if (P::Color(current) == 0 && current->parent->parent == current) {
        node = current->right;
    } else if (current->left != P::Nil()) {
        typename P::Node *x = current->left;
        while (x->right != P::Nil())
            x = x->right;
        node = x;
    } else {
        typename P::Node *up = current->parent;
        if (current == up->left) {
            do {
                node = up;
                up = up->parent;
            } while (node == up->left);
        }
        node = up;
    }
}

/* const_iterator::_Inc: *node moves to the in-order successor; from the last element to the header node */
template <class P> void TreeNext(typename P::Node *&node)
{
    if (node->right != P::Nil()) {
        typename P::Node *x = node->right;
        while (x->left != P::Nil())
            x = x->left;
        node = x;
    } else {
        typename P::Node *up = node->parent;
        while (node == up->right) {
            node = up;
            up = up->parent;
        }
        if (node->right != up)
            node = up;
    }
}

/* _Tree::_Lbound: the first node whose key is not less than the key, or the header node */
template <class P> typename P::Node *TreeLowerBound(Tree<typename P::Node> &tree, const typename P::Value &value)
{
    typename P::Node *result = tree.head;
    for (typename P::Node *x = tree.head->parent; x != P::Nil();) {
        if (P::Less(x, value))
            x = x->right;
        else {
            result = x;
            x = x->left;
        }
    }
    return result;
}

/* _Tree::_Ubound: the first node whose key is greater than the key, or the header node */
template <class P> typename P::Node *TreeUpperBound(Tree<typename P::Node> &tree, const typename P::Value &value)
{
    typename P::Node *result = tree.head;
    for (typename P::Node *x = tree.head->parent; x != P::Nil();) {
        if (P::Less(value, x)) {
            result = x;
            x = x->left;
        } else
            x = x->right;
    }
    return result;
}

/* _Tree::_Insert: a new node with the value below y (x is the nil node the descent ended on), then the rebalancing */
template <class P>
typename P::Node *TreeInsertAt(Tree<typename P::Node> &tree, typename P::Node *x, typename P::Node *y,
                               const typename P::Value &value)
{
    using Node = typename P::Node;
    Node *const z = static_cast<Node *>(OperatorNew(sizeof(Node)));
    z->parent = y;
    P::Color(z) = 0;
    z->left = P::Nil();
    z->right = P::Nil();
    P::Construct(z, value);
    ++tree.size;
    if (y == tree.head || x != P::Nil() || P::Less(value, y)) {
        y->left = z;
        if (y == tree.head) {
            tree.head->parent = z;
            tree.head->right = z;
        } else if (y == tree.head->left)
            tree.head->left = z;
    } else {
        y->right = z;
        if (y == tree.head->right)
            tree.head->right = z;
    }
    for (Node *current = z; current != tree.head->parent && P::Color(current->parent) == 0;) {
        if (current->parent == current->parent->parent->left) {
            Node *const uncle = current->parent->parent->right;
            if (P::Color(uncle) == 0) {
                P::Color(current->parent) = 1;
                P::Color(uncle) = 1;
                P::Color(current->parent->parent) = 0;
                current = current->parent->parent;
            } else {
                if (current == current->parent->right) {
                    current = current->parent;
                    TreeRotateLeft<P>(tree, current);
                }
                P::Color(current->parent) = 1;
                P::Color(current->parent->parent) = 0;
                TreeRotateRight<P>(tree, current->parent->parent);
            }
        } else {
            Node *const uncle = current->parent->parent->left;
            if (P::Color(uncle) == 0) {
                P::Color(current->parent) = 1;
                P::Color(uncle) = 1;
                P::Color(current->parent->parent) = 0;
                current = current->parent->parent;
            } else {
                if (current == current->parent->left) {
                    current = current->parent;
                    TreeRotateRight<P>(tree, current);
                }
                P::Color(current->parent) = 1;
                P::Color(current->parent->parent) = 0;
                TreeRotateLeft<P>(tree, current->parent->parent);
            }
        }
    }
    P::Color(tree.head->parent) = 1;
    return z;
}

/* _Tree::insert: the node of the value's key; inserted says whether it is new (always in a multi tree) */
template <class P>
typename P::Node *TreeInsert(Tree<typename P::Node> &tree, const typename P::Value &value, bool &inserted)
{
    using Node = typename P::Node;
    Node *x = tree.head->parent;
    Node *y = tree.head;
    bool less = true;
    while (x != P::Nil()) {
        y = x;
        less = P::Less(value, x);
        x = less ? x->left : x->right;
    }
    inserted = true;
    if (tree.multi)
        return TreeInsertAt<P>(tree, x, y, value);
    Node *previous = y;
    if (less) {
        if (y == tree.head->left)
            return TreeInsertAt<P>(tree, x, y, value);
        TreePrevious<P>(previous);
    }
    if (P::Less(previous, value))
        return TreeInsertAt<P>(tree, x, y, value);
    inserted = false;
    return previous;
}

}

#endif
