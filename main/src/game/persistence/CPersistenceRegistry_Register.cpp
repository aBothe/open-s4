/* game/persistence/CPersistenceRegistry_Register.cpp - 0x409770: the registration of the persistent classes. Each call of
 * RegisterClass (0x408770; cdecl: the address of the class's id variable, the factory that reads an object from a stream,
 * and the id, 0 for the next free one) adds one class to the registry. A flag keeps it to the first run.
 * RegisterClass: the insert-or-overwrite of the registry map, the lower-bound walk inlined as in the original; the tree's
 * _Insert (0x409380) and its
 * _Decrement are those of msvc6_tree.h and msvc6_map.h. */
#include "msvc6_tree.h"
#include "msvc6.h"
#include "game/persistence/CPersistenceRegistry.hpp"

namespace {
struct ClassEntry {
    uint32_t idVariable; /* the address of the class's id global */
    uint32_t factory;    /* the address of its stream factory */
};

/* 78 entries, in the original's order */
const ClassEntry kClasses[] = {
    {0x00628180u, 0x00409D40u}, {0x0062A044u, 0x00409EC0u}, {0x00627750u, 0x00409E60u}, {0x006276A0u, 0x0040A0A0u},
    {0x00626C80u, 0x00409F20u}, {0x00626CC4u, 0x00409F80u}, {0x00626CE0u, 0x00409FE0u}, {0x00626CA0u, 0x0040A040u},
    {0x00626AD0u, 0x00409E00u}, {0x006276C4u, 0x0040A100u}, {0x00627700u, 0x0040A160u}, {0x0062772Cu, 0x0040A1C0u},
    {0x00627AD0u, 0x0040A220u}, {0x00627AD4u, 0x0040A280u}, {0x00627AD8u, 0x0040A2E0u}, {0x00627ADCu, 0x0040A3A0u},
    {0x00628138u, 0x0040A400u}, {0x0062815Cu, 0x0040A460u}, {0x00628974u, 0x0040A4C0u}, {0x00628A1Cu, 0x0040A580u},
    {0x00628AA4u, 0x0040A5E0u}, {0x00628AA8u, 0x0040A6A0u}, {0x00628AACu, 0x0040A700u}, {0x00628AB0u, 0x0040A760u},
    {0x00628AB4u, 0x0040A7C0u}, {0x006291E4u, 0x0040A520u}, {0x00629218u, 0x0040A880u}, {0x0062921Cu, 0x0040A8E0u},
    {0x00629220u, 0x0040A940u}, {0x006293D8u, 0x0040A9A0u}, {0x006293DCu, 0x0040AA00u}, {0x006293E0u, 0x0040AA60u},
    {0x006293E4u, 0x0040AAC0u}, {0x00629474u, 0x0040AB20u}, {0x00629478u, 0x0040A340u}, {0x0062947Cu, 0x0040AB80u},
    {0x006294BCu, 0x0040ABE0u}, {0x006294DCu, 0x0040AC40u}, {0x0062963Cu, 0x0040ACA0u}, {0x00629D44u, 0x0040B300u},
    {0x0062965Cu, 0x0040AD00u}, {0x006296F8u, 0x0040AD60u}, {0x00629730u, 0x0040ADC0u}, {0x00629750u, 0x0040AE20u},
    {0x006299FCu, 0x0040AE80u}, {0x00629B9Cu, 0x0040AEE0u}, {0x00629CE8u, 0x0040AF40u}, {0x00629F40u, 0x0040AFA0u},
    {0x00629FC4u, 0x0040B000u}, {0x00629FE4u, 0x0040B060u}, {0x0062A004u, 0x0040B120u}, {0x0062BEC4u, 0x0040B180u},
    {0x0062BF14u, 0x0040B1E0u}, {0x0062BF80u, 0x0040B0C0u}, {0x0062C03Cu, 0x0040B240u}, {0x0062C0C0u, 0x0040B2A0u},
    {0x0062C114u, 0x0040B3C0u}, {0x0062C210u, 0x0040B420u}, {0x0062C218u, 0x0040B480u}, {0x0062C214u, 0x0040B4E0u},
    {0x0062C21Cu, 0x0040B540u}, {0x0062C2B8u, 0x0040B5A0u}, {0x0062C30Cu, 0x0040B600u}, {0x0062C50Cu, 0x0040B660u},
    {0x0062C728u, 0x00409DA0u}, {0x0062C724u, 0x00409CE0u}, {0x0064FFF8u, 0x0040B960u}, {0x00650224u, 0x0040B900u},
    {0x0064EDB0u, 0x0040B8A0u}, {0x00628A20u, 0x0040A640u}, {0x0062C510u, 0x0040B6C0u}, {0x0062C518u, 0x0040B720u},
    {0x0062C514u, 0x0040B780u}, {0x0062C51Cu, 0x0040B7E0u}, {0x0062C038u, 0x0040B360u}, {0x0062C650u, 0x0040B840u},
    {0x00628AB8u, 0x0040A820u}, {0x00629C6Cu, 0x0040B9C0u},
};

}

namespace game::persistence {

void RegisterClasses()
{
    uint8_t &registered = ClassesRegistered();
    if (registered != 0)
        return;
    for (const ClassEntry &entry : kClasses)
        RegisterClass(reinterpret_cast<uint32_t *>(entry.idVariable), reinterpret_cast<void *>(entry.factory), 0);
    registered = 1;
}

}

namespace {

using game::persistence::PersistenceRegistryNode;

/* the value_type of the registry map: the class id and the value, which is 0 when the node is made and is set to the
   factory by RegisterClass afterwards */
struct RegistryEntry {
    uint32_t classId;
    void    *factory;
};

/* the policy of msvc6_tree.h for the registry map: the nil node is at 0x6829F8, the colour follows the node */
struct RegistryMap {
    /* PersistenceRegistryNode with the colour; its links typed as the tree code walks them */
    struct Node {
        Node                              *left, *parent, *right;
        uint32_t                           classId;
        game::persistence::PersistenceFactory factory;
        int                                color; /* +0x14: 1 black, 0 red */
    };
    using Value = RegistryEntry;

    static Node *Nil() { return reinterpret_cast<Node *>(game::persistence::PersistenceRegistryNil()); }
    static int &Color(Node *node) { return node->color; }
    static bool Less(const Value &value, const Node *node) { return value.classId < node->classId; }
    static void Construct(Node *node, const Value &value)
    {
        node->classId = value.classId;
        node->factory = reinterpret_cast<game::persistence::PersistenceFactory>(value.factory);
    }
};
static_assert(sizeof(RegistryMap::Node) == 0x18, "a registry node is 0x18 bytes");

/* _Tree::_Insert (0x409380) */
PersistenceRegistryNode *InsertNode(msvc6::Tree<PersistenceRegistryNode> &tree, PersistenceRegistryNode *where,
                                    PersistenceRegistryNode *parent, const RegistryEntry &entry)
{
    static_assert(offsetof(RegistryMap::Node, classId) == offsetof(PersistenceRegistryNode, classId), "registry node");
    auto &map = reinterpret_cast<msvc6::Tree<RegistryMap::Node> &>(tree);
    return reinterpret_cast<PersistenceRegistryNode *>(msvc6::TreeInsertAt<RegistryMap>(
        map, reinterpret_cast<RegistryMap::Node *>(where), reinterpret_cast<RegistryMap::Node *>(parent), entry));
}

}

namespace game::persistence {

/* 0x408770 (cdecl; three stack arguments; plain ret). */
void RegisterClass(uint32_t *idVariable, void *factory, uint32_t id)
{
    if (id == 0) {                                      /* test ecx, ecx: the next free id, post-incremented */
        uint32_t &next = NextFreeClassId();
        id = next;
        next = next + 1;
    }
    *idVariable = id;                                   /* mov [eax], ecx */

    msvc6::Tree<PersistenceRegistryNode> &tree = PersistenceRegistry();
    PersistenceRegistryNode *const nil = PersistenceRegistryNil();
    PersistenceRegistryNode *parent = tree.head;        /* edi: the last node the walk visited (the head at first) */
    PersistenceRegistryNode *where = tree.head->parent; /* esi: the root */
    bool less = true;                                   /* al: id < the last visited node's id */
    while (where != nil) {
        parent = where;
        less = id < where->classId;
        where = less ? where->left : where->right;
    }

    RegistryEntry entry = {id, nullptr};
    PersistenceRegistryNode *node;
    if (tree.multi != 0) {                              /* cl = [0x6829E8]: the multimap form always inserts */
        node = InsertNode(tree, where, parent, entry);
    } else if (less && parent == tree.head->left) {     /* the walk ended at begin(): insert without a search */
        node = InsertNode(tree, where, parent, entry);
    } else {
        PersistenceRegistryNode *previous = parent;
        if (less) {
            /* _Tree::_Decrement (0x409620) is msvc6::TreeDecrementNode: the same branches and nil on this node layout */
            using RawNode = msvc6::TreeNode<msvc6::Opaque<4>>;
            RawNode *iterator = reinterpret_cast<RawNode *>(previous);
            msvc6::TreeDecrementNode(&iterator, reinterpret_cast<const RawNode *>(nil));
            previous = reinterpret_cast<PersistenceRegistryNode *>(iterator);
        }
        /* the entry exists when its predecessor's id is not less than the id; else a new node after the parent */
        node = previous->classId < id ? InsertNode(tree, where, parent, entry) : previous;
    }
    node->factory = reinterpret_cast<PersistenceFactory>(factory); /* mov [eax+0x10], factory */
}

}

void CC_CDECL S4R_PersistenceRegistry_RegisterClasses()
{
    game::persistence::RegisterClasses();
    S4R_NO_TAIL_JUMP();
}

/* 0x408770 (cdecl, three stack arguments; plain ret; the original's eax after it is not read: RegisterClasses ignores it) */
void CC_CDECL S4R_PersistenceRegistry_Register(uint32_t *idVariable, void *factory, uint32_t id)
{
    game::persistence::RegisterClass(idVariable, factory, id);
    S4R_NO_TAIL_JUMP();
}
