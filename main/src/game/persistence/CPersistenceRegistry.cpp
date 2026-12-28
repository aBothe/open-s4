/**
 * @file CPersistenceRegistry.cpp
 * @brief PersistenceRegistry (a guess: the registry of the persistent classes, tree object at 0x6829E0, nil at 0x6829F8, node key = class id at +0xC)
 * @details
 *   the lower bound 0x4095F0 (`LowerBound`, thiscall, one argument: a pointer to the id; ret 4): from the root, a node whose id is not less than the key is kept and the walk goes left, else right; the head when none qualifies. Boundary: none (leaf). Checked: `checkrets` 2151 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not confirmed by a test: the lookup is called only by the persistence reader 0x4088D0 (still original), which the seed runs may not exercise.
 *
 *   `src/game/persistence/CPersistenceRegistry.cpp` (reader)
 *   the reader 0x4088D0 (cdecl, the stream; ret 0): reads the class id (`>>` unsigned long), throws the (de)-serialisation error (exception object with vtable 0x5C1F8C, throw info 0x60C8F8) when the stream's fail or bad bits are set, looks the id up (0x4095F0, rebuilt), throws the bad class id error (0x5C1F84, 0x60C8E8) when the id is missing or the entry's id is greater, else calls the entry's factory (+0x10) with the stream. Boundary: the throw is the game's `_CxxThrowException` (0x5B0280, not rebuilt; the exception objects are the original's vtables, the EH frame is not reproduced); the factories are the classes' own readers (original). Checked: `checkrets` 2152 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not confirmed by a test: the reader runs only when a persistent object is loaded (the save load), which the seed runs do not exercise.
 */

/* game/persistence/CPersistenceRegistry.cpp - the lower bound of a class id in the persistence registry (CPersistenceRegistry.hpp):
   0x4095F0 (thiscall; ret 4). Walks from the root: a node whose id is not less than the key is the candidate and
   the walk goes left; otherwise it goes right. The head is returned when no node qualifies. */
#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/PersistenceRegistryNode.hpp"

using game::persistence::PersistenceRegistryNode;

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
    msvc6::CxxThrowException(&exc, info);
    /* not reached: _CxxThrowException does not return */
}

}

/* 0x4095F0 (thiscall; ret 4) */
PersistenceRegistryNode *CC_THISCALL S4R_PersistenceRegistry_LowerBound(
    msvc6::Tree<PersistenceRegistryNode> *tree, const uint32_t *key)
{
    PersistenceRegistryNode *const nil = game::persistence::PersistenceRegistryNil();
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
        ThrowPersistenceError((const void *)EXE_ADDRESS(0x005C1F8C), (const void *)EXE_ADDRESS(0x0060C8F8));

    msvc6::Tree<PersistenceRegistryNode> &registry = game::persistence::PersistenceRegistry();
    PersistenceRegistryNode *const found = S4R_PersistenceRegistry_LowerBound(&registry, &id);
    if (found == registry.head || id < found->classId)
        ThrowPersistenceError((const void *)EXE_ADDRESS(0x005C1F84), (const void *)EXE_ADDRESS(0x0060C8E8));

    return found->factory(stream);
}
