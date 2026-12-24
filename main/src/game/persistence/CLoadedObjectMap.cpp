/*
 * CLoadedObjectMap.cpp - CLoadedObjectMap::Set (0x40C090): the original inlines std::map::insert; the tree's _Insert
 * (0x40CB10) and the iterator's _Dec (0x40CE00) are library code and stay calls.
 */
#include "s4.h"
#include "game/persistence/CLoadedObjectMap.hpp"

namespace game::persistence {

void CLoadedObjectMap::Set(uint32_t id, void *object)
{
    /* _Tree::_Insert(result, x, y, value) (thiscall, ret 0x10) and iterator::_Dec (thiscall on the iterator) */
    using LoadedMapInsertFn = Node **(CC_THISCALL *)(msvc6::Tree<Node> *, Node **, Node *, Node *, const Entry *);
    using DecrementFn = void (CC_THISCALL *)(Node **);
    const LoadedMapInsertFn insert = reinterpret_cast<LoadedMapInsertFn>(0x0040CB10);

    msvc6::Tree<Node> &tree = Tree();
    const Entry entry = {id, nullptr};
    Node *parent = tree.head;
    Node *node = tree.head->parent; /* the root */
    bool less = true;
    while (node != Nil()) {
        parent = node;
        less = id < node->id;
        node = less ? node->left : node->right;
    }

    Node *found = nullptr;
    if (tree.multi) {
        insert(&tree, &found, node, parent, &entry);
    } else {
        Node *previous = parent;
        if (less && previous == tree.head->left) { /* begin() */
            insert(&tree, &found, node, parent, &entry);
        } else {
            if (less)
                reinterpret_cast<DecrementFn>(0x0040CE00)(&previous);
            if (previous->id < id)
                insert(&tree, &found, node, parent, &entry);
            else
                found = previous;
        }
    }
    found->object = object;
}

}

/* 0x40C090 (plain ret) */
void CC_CDECL S4R_CLoadedObjectMap_Set(uint32_t id, void *object)
{
    game::persistence::CLoadedObjectMap::Set(id, object);
    S4R_NO_TAIL_JUMP();
}
