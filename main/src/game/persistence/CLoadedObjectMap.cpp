/*
 * CLoadedObjectMap.cpp - CLoadedObjectMap::Set (0x40C090): the original inlines std::map::insert; the tree's _Insert
 * (0x40CB10) and the iterator's _Dec (0x40CE00) are library code and stay calls.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/persistence/CLoadedObjectMap.hpp"

namespace game::persistence {

void CLoadedObjectMap::Set(uint32_t id, void *object)
{
    /* _Tree::_Insert(result, x, y, value) (thiscall, ret 0x10) and iterator::_Dec (thiscall on the iterator) */
    using LoadedMapInsertFn = Node **(CC_THISCALL *)(msvc6::Tree<Node> *, Node **, Node *, Node *, const Entry *);
    using DecrementFn = void (CC_THISCALL *)(Node **);
    const LoadedMapInsertFn insert = reinterpret_cast<LoadedMapInsertFn>(EXE_ADDRESS(0x0040CB10));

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
                reinterpret_cast<DecrementFn>(EXE_ADDRESS(0x0040CE00))(&previous);
            if (previous->id < id)
                insert(&tree, &found, node, parent, &entry);
            else
                found = previous;
        }
    }
    found->object = object;
}

/* 0x40CD80 (thiscall on the tree, one stack argument: the address of the key; ret 4): _Tree::lower_bound. Returns the first
 * node whose id is not less than the key, or the header node when there is none. */
static CLoadedObjectMap::Node *LowerBoundId(msvc6::Tree<CLoadedObjectMap::Node> *tree, const uint32_t *key)
{
    using LowerBoundFn = CLoadedObjectMap::Node *(CC_THISCALL *)(msvc6::Tree<CLoadedObjectMap::Node> *, const uint32_t *);
    return reinterpret_cast<LowerBoundFn>(EXE_ADDRESS(0x0040CD80))(tree, key);
}

/* 0x40C310 (cdecl, one stack argument: the id; plain ret) */
void *CLoadedObjectMap::Get(uint32_t id)
{
    msvc6::Tree<Node> &tree = Tree();
    Node *const node = LowerBoundId(&tree, &id);
    /* no node: the value slot of the header is returned, as the original does */
    if (node == tree.head || id < node->id)
        return tree.head->object;
    return node->object;
}

/* 0x40C360 (cdecl, one stack argument: the id; plain ret) */
void *CLoadedObjectMap::Find(uint32_t id)
{
    msvc6::Tree<Node> &tree = Tree();
    Node *const node = LowerBoundId(&tree, &id);
    if (node == tree.head || id < node->id)
        return nullptr;
    return node->object;
}

uint32_t CLoadedObjectMap::ReadId(msvc6::IStream &in)
{
    unsigned long id; /* not initialised in the original: the stream writes it */
    in >> &id;

    /* the ios_base of the stream: its virtual base displacement is the vbtable's second dword; the state is at +4 */
    const int32_t *const vbtable = *reinterpret_cast<const int32_t *const *>(&in);
    const uint8_t state = reinterpret_cast<const uint8_t *>(&in)[vbtable[1] + 4];
    if (state & 6) {
        /* the (de)-serialisation error: an object of its vtable alone (0x5C1F8C), with the throw info 0x60C8F8 */
        const void *exception = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F8C));
        msvc6::CxxThrowException(&exception, reinterpret_cast<const void *>(EXE_ADDRESS(0x0060C8F8)));
    }
    return id;
}

}

/* 0x408BD0 (plain ret) */
uint32_t CC_CDECL S4R_CLoadedObjectMap_ReadId(msvc6::IStream *in)
{
    const uint32_t id = game::persistence::CLoadedObjectMap::ReadId(*in);
    S4R_NO_TAIL_JUMP();
    return id;
}

/* 0x40C310 (plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_Get(uint32_t id)
{
    void *object = game::persistence::CLoadedObjectMap::Get(id);
    S4R_NO_TAIL_JUMP();
    return object;
}

/* 0x40C360 (plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_Find(uint32_t id)
{
    void *object = game::persistence::CLoadedObjectMap::Find(id);
    S4R_NO_TAIL_JUMP();
    return object;
}

/* 0x40C090 (plain ret) */
void CC_CDECL S4R_CLoadedObjectMap_Set(uint32_t id, void *object)
{
    game::persistence::CLoadedObjectMap::Set(id, object);
    S4R_NO_TAIL_JUMP();
}
