/*
 * CLoadedObjectMap.cpp - CLoadedObjectMap::Set (0x40C090): the original inlines std::map::insert. The tree operations
 * (_Insert 0x40CB10, iterator::_Dec 0x40CE00, lower_bound 0x40CD80 in the exe) are those of msvc6_tree.h.
 */
#include "s4.h"
#include "game/persistence/CLoadedObjectMap.hpp"
#include "msvc6_tree.h"

namespace game::persistence {

namespace {

/* the map's node as it is allocated: the colour follows the key-value pair */
struct ColouredNode {
    ColouredNode *left;
    ColouredNode *parent;
    ColouredNode *right;
    uint32_t      id;
    void         *object;
    int           colour;
};
static_assert(sizeof(ColouredNode) == 0x18, "a map node");

struct LoadedMapPolicy {
    using Node = ColouredNode;
    using Value = CLoadedObjectMap::Entry;
    static Node *Nil() { return reinterpret_cast<Node *>(CLoadedObjectMap::Nil()); }
    static int &Color(Node *node) { return node->colour; }
    static bool Less(const Value &value, const Node *node) { return value.id < node->id; }
    static bool Less(const Node *node, const Value &value) { return node->id < value.id; }
    static void Construct(Node *node, const Value &value)
    {
        node->id = value.id;
        node->object = value.object;
    }
};

msvc6::Tree<ColouredNode> &ColouredTree()
{
    return reinterpret_cast<msvc6::Tree<ColouredNode> &>(CLoadedObjectMap::Tree());
}

}

void CLoadedObjectMap::Set(uint32_t id, void *object)
{
    bool inserted;
    msvc6::TreeInsert<LoadedMapPolicy>(ColouredTree(), {id, nullptr}, inserted)->object = object;
}

/* _Tree::lower_bound: the first node whose id is not less than the key, or the header node when there is none */
static CLoadedObjectMap::Node *LowerBoundId(uint32_t id)
{
    return reinterpret_cast<CLoadedObjectMap::Node *>(
        msvc6::TreeLowerBound<LoadedMapPolicy>(ColouredTree(), {id, nullptr}));
}

/* 0x40C310 (cdecl, one stack argument: the id; plain ret) */
void *CLoadedObjectMap::Get(uint32_t id)
{
    msvc6::Tree<Node> &tree = Tree();
    Node *const node = LowerBoundId(id);
    /* no node: the value slot of the header is returned, as the original does */
    if (node == tree.head || id < node->id)
        return tree.head->object;
    return node->object;
}

/* 0x40C360 (cdecl, one stack argument: the id; plain ret) */
void *CLoadedObjectMap::Find(uint32_t id)
{
    msvc6::Tree<Node> &tree = Tree();
    Node *const node = LowerBoundId(id);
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
        const void *exception = reinterpret_cast<const void *>(0x005C1F8Cu);
        msvc6::CxxThrowException(&exception, reinterpret_cast<const void *>(0x0060C8F8u));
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
