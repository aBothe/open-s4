/* game/CPersistenceRegistry.cpp - the lower bound of a class id in the persistence registry (CPersistenceRegistry.hpp):
   0x4095F0 (thiscall; ret 4). Walks from the root: a node whose id is not less than the key is the candidate and
   the walk goes left; otherwise it goes right. The head is returned when no node qualifies. */
#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/CPersistenceRegistry.hpp"

using game::simulation::PersistenceRegistryNode;

namespace {

/* the two exception objects of the reader: each holds only its vtable (0x5C1F8C, 0x5C1F84) and is thrown with its
   throw info (0x60C8F8, 0x60C8E8) through the game's _CxxThrowException (0x5B0280, stdcall, does not return) */
struct PersistenceReadException {
    const void *vtable;
};

void ThrowPersistenceError(const void *vtable, const void *info)
{
    PersistenceReadException exc;
    exc.vtable = vtable;
    ((void (CC_STDCALL *)(void *, const void *))0x005B0280)(&exc, info);
    /* not reached: _CxxThrowException does not return */
}

}

/* 0x4095F0 (thiscall; ret 4) */
PersistenceRegistryNode *CC_THISCALL S4R_PersistenceRegistry_LowerBound(
    msvc6::Tree<PersistenceRegistryNode> *tree, const uint32_t *key)
{
    PersistenceRegistryNode *const nil = game::simulation::PersistenceRegistryNil();
    PersistenceRegistryNode *result = tree->head;
    PersistenceRegistryNode *node = tree->head->parent;   /* the root */

    while (node != nil) {
        if (node->classId >= *key) {
            result = node;
            node = node->left;
        } else {
            node = node->right;
        }
    }
    return result;
}

/* 0x4088D0 (cdecl; ret 0): the reader of a persistent object. The stream's state (the byte at its base displacement
   + 4, bits 2 and 4 = fail and bad) is checked first; a failed stream throws the (de)-serialisation error (0x5C1F8C,
   0x60C8F8). Then the id is looked up; an id that is not in the registry (or whose entry has a greater id) throws
   the bad class id error (0x5C1F84, 0x60C8E8). Otherwise the entry's factory reads the object. */
void *CC_CDECL S4R_PersistenceRegistry_ReadObject(void *stream)
{
    msvc6::IStream &in = *static_cast<msvc6::IStream *>(stream);
    uint32_t id = 0;
    in >> &id;

    /* the stream's virtual base displacement: the vtable's second dword */
    const void *const vtbl = *static_cast<void *const *>(stream);
    const int32_t disp = static_cast<const int32_t *>(vtbl)[1];
    const uint8_t state = static_cast<const uint8_t *>(stream)[disp + 4];
    if (state & 6)
        ThrowPersistenceError((const void *)0x005C1F8C, (const void *)0x0060C8F8);

    msvc6::Tree<PersistenceRegistryNode> &registry = game::simulation::PersistenceRegistry();
    PersistenceRegistryNode *const found = S4R_PersistenceRegistry_LowerBound(&registry, &id);
    if (found == registry.head || id < found->classId)
        ThrowPersistenceError((const void *)0x005C1F84, (const void *)0x0060C8E8);

    return found->factory(stream);
}
