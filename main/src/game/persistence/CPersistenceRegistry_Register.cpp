/* game/persistence/CPersistenceRegistry_Register.cpp - 0x409770: the registration of the persistent classes. Each call of
 * RegisterClass (0x408770; cdecl: the address of the class's id variable, the factory that reads an object from a stream,
 * and the id, 0 for the next free one) adds one class to the registry. A flag keeps it to the first run.
 * RegisterClass: the insert-or-overwrite of the registry map, the lower-bound walk inlined as in the original; the tree's
 * _Insert (0x409380) is library code and stays a call, its _Decrement is msvc6::TreeDecrementNode. */
#include "msvc6.h"
#include "game/persistence/CPersistenceRegistry.hpp"

namespace {
struct ClassEntry {
    uint32_t idVariable; /* the address of the class's id global */
    uint32_t factory;    /* the address of its stream factory */
};

/* 78 entries, in the original's order */
const ClassEntry kClasses[] = {
    {EXE_ADDRESS(0x00628180), EXE_ADDRESS(0x00409D40)}, {EXE_ADDRESS(0x0062A044), EXE_ADDRESS(0x00409EC0)}, {EXE_ADDRESS(0x00627750), EXE_ADDRESS(0x00409E60)}, {EXE_ADDRESS(0x006276A0), EXE_ADDRESS(0x0040A0A0)},
    {EXE_ADDRESS(0x00626C80), EXE_ADDRESS(0x00409F20)}, {EXE_ADDRESS(0x00626CC4), EXE_ADDRESS(0x00409F80)}, {EXE_ADDRESS(0x00626CE0), EXE_ADDRESS(0x00409FE0)}, {EXE_ADDRESS(0x00626CA0), EXE_ADDRESS(0x0040A040)},
    {EXE_ADDRESS(0x00626AD0), EXE_ADDRESS(0x00409E00)}, {EXE_ADDRESS(0x006276C4), EXE_ADDRESS(0x0040A100)}, {EXE_ADDRESS(0x00627700), EXE_ADDRESS(0x0040A160)}, {EXE_ADDRESS(0x0062772C), EXE_ADDRESS(0x0040A1C0)},
    {EXE_ADDRESS(0x00627AD0), EXE_ADDRESS(0x0040A220)}, {EXE_ADDRESS(0x00627AD4), EXE_ADDRESS(0x0040A280)}, {EXE_ADDRESS(0x00627AD8), EXE_ADDRESS(0x0040A2E0)}, {EXE_ADDRESS(0x00627ADC), EXE_ADDRESS(0x0040A3A0)},
    {EXE_ADDRESS(0x00628138), EXE_ADDRESS(0x0040A400)}, {EXE_ADDRESS(0x0062815C), EXE_ADDRESS(0x0040A460)}, {EXE_ADDRESS(0x00628974), EXE_ADDRESS(0x0040A4C0)}, {EXE_ADDRESS(0x00628A1C), EXE_ADDRESS(0x0040A580)},
    {EXE_ADDRESS(0x00628AA4), EXE_ADDRESS(0x0040A5E0)}, {EXE_ADDRESS(0x00628AA8), EXE_ADDRESS(0x0040A6A0)}, {EXE_ADDRESS(0x00628AAC), EXE_ADDRESS(0x0040A700)}, {EXE_ADDRESS(0x00628AB0), EXE_ADDRESS(0x0040A760)},
    {EXE_ADDRESS(0x00628AB4), EXE_ADDRESS(0x0040A7C0)}, {EXE_ADDRESS(0x006291E4), EXE_ADDRESS(0x0040A520)}, {EXE_ADDRESS(0x00629218), EXE_ADDRESS(0x0040A880)}, {EXE_ADDRESS(0x0062921C), EXE_ADDRESS(0x0040A8E0)},
    {EXE_ADDRESS(0x00629220), EXE_ADDRESS(0x0040A940)}, {EXE_ADDRESS(0x006293D8), EXE_ADDRESS(0x0040A9A0)}, {EXE_ADDRESS(0x006293DC), EXE_ADDRESS(0x0040AA00)}, {EXE_ADDRESS(0x006293E0), EXE_ADDRESS(0x0040AA60)},
    {EXE_ADDRESS(0x006293E4), EXE_ADDRESS(0x0040AAC0)}, {EXE_ADDRESS(0x00629474), EXE_ADDRESS(0x0040AB20)}, {EXE_ADDRESS(0x00629478), EXE_ADDRESS(0x0040A340)}, {EXE_ADDRESS(0x0062947C), EXE_ADDRESS(0x0040AB80)},
    {EXE_ADDRESS(0x006294BC), EXE_ADDRESS(0x0040ABE0)}, {EXE_ADDRESS(0x006294DC), EXE_ADDRESS(0x0040AC40)}, {EXE_ADDRESS(0x0062963C), EXE_ADDRESS(0x0040ACA0)}, {EXE_ADDRESS(0x00629D44), EXE_ADDRESS(0x0040B300)},
    {EXE_ADDRESS(0x0062965C), EXE_ADDRESS(0x0040AD00)}, {EXE_ADDRESS(0x006296F8), EXE_ADDRESS(0x0040AD60)}, {EXE_ADDRESS(0x00629730), EXE_ADDRESS(0x0040ADC0)}, {EXE_ADDRESS(0x00629750), EXE_ADDRESS(0x0040AE20)},
    {EXE_ADDRESS(0x006299FC), EXE_ADDRESS(0x0040AE80)}, {EXE_ADDRESS(0x00629B9C), EXE_ADDRESS(0x0040AEE0)}, {EXE_ADDRESS(0x00629CE8), EXE_ADDRESS(0x0040AF40)}, {EXE_ADDRESS(0x00629F40), EXE_ADDRESS(0x0040AFA0)},
    {EXE_ADDRESS(0x00629FC4), EXE_ADDRESS(0x0040B000)}, {EXE_ADDRESS(0x00629FE4), EXE_ADDRESS(0x0040B060)}, {EXE_ADDRESS(0x0062A004), EXE_ADDRESS(0x0040B120)}, {EXE_ADDRESS(0x0062BEC4), EXE_ADDRESS(0x0040B180)},
    {EXE_ADDRESS(0x0062BF14), EXE_ADDRESS(0x0040B1E0)}, {EXE_ADDRESS(0x0062BF80), EXE_ADDRESS(0x0040B0C0)}, {EXE_ADDRESS(0x0062C03C), EXE_ADDRESS(0x0040B240)}, {EXE_ADDRESS(0x0062C0C0), EXE_ADDRESS(0x0040B2A0)},
    {EXE_ADDRESS(0x0062C114), EXE_ADDRESS(0x0040B3C0)}, {EXE_ADDRESS(0x0062C210), EXE_ADDRESS(0x0040B420)}, {EXE_ADDRESS(0x0062C218), EXE_ADDRESS(0x0040B480)}, {EXE_ADDRESS(0x0062C214), EXE_ADDRESS(0x0040B4E0)},
    {EXE_ADDRESS(0x0062C21C), EXE_ADDRESS(0x0040B540)}, {EXE_ADDRESS(0x0062C2B8), EXE_ADDRESS(0x0040B5A0)}, {EXE_ADDRESS(0x0062C30C), EXE_ADDRESS(0x0040B600)}, {EXE_ADDRESS(0x0062C50C), EXE_ADDRESS(0x0040B660)},
    {EXE_ADDRESS(0x0062C728), EXE_ADDRESS(0x00409DA0)}, {EXE_ADDRESS(0x0062C724), EXE_ADDRESS(0x00409CE0)}, {EXE_ADDRESS(0x0064FFF8), EXE_ADDRESS(0x0040B960)}, {EXE_ADDRESS(0x00650224), EXE_ADDRESS(0x0040B900)},
    {EXE_ADDRESS(0x0064EDB0), EXE_ADDRESS(0x0040B8A0)}, {EXE_ADDRESS(0x00628A20), EXE_ADDRESS(0x0040A640)}, {EXE_ADDRESS(0x0062C510), EXE_ADDRESS(0x0040B6C0)}, {EXE_ADDRESS(0x0062C518), EXE_ADDRESS(0x0040B720)},
    {EXE_ADDRESS(0x0062C514), EXE_ADDRESS(0x0040B780)}, {EXE_ADDRESS(0x0062C51C), EXE_ADDRESS(0x0040B7E0)}, {EXE_ADDRESS(0x0062C038), EXE_ADDRESS(0x0040B360)}, {EXE_ADDRESS(0x0062C650), EXE_ADDRESS(0x0040B840)},
    {EXE_ADDRESS(0x00628AB8), EXE_ADDRESS(0x0040A820)}, {EXE_ADDRESS(0x00629C6C), EXE_ADDRESS(0x0040B9C0)},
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

/* _Tree::_Insert (0x409380; thiscall on the tree; four stack arguments: the result (the new node is written to it), the
   node where the walk ended, its parent, the entry; ret 0x10). The original pushes a fifth argument, a bool pointer: the
   caller's pair copy (0x409360, ret 8) reads it after the call as the pair's flag. The callee never reads it, and the flag
   is not needed by Register, so it is not passed here. */
using RegistryInsertFn = PersistenceRegistryNode **(CC_THISCALL *)(msvc6::Tree<PersistenceRegistryNode> *, PersistenceRegistryNode **,
                                                                   PersistenceRegistryNode *, PersistenceRegistryNode *,
                                                                   const RegistryEntry *);

PersistenceRegistryNode *InsertNode(msvc6::Tree<PersistenceRegistryNode> &tree, PersistenceRegistryNode *where,
                                    PersistenceRegistryNode *parent, const RegistryEntry &entry)
{
    PersistenceRegistryNode *inserted = nullptr;
    reinterpret_cast<RegistryInsertFn>(EXE_ADDRESS(0x00409380))(&tree, &inserted, where, parent, &entry);
    return inserted;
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
