/* game/CPersistenceRegistry.cpp - the lower bound of a class id in the persistence registry (CPersistenceRegistry.hpp):
   0x4095F0 (thiscall; ret 4). Walks from the root: a node whose id is not less than the key is the candidate and
   the walk goes left; otherwise it goes right. The head is returned when no node qualifies. */
#include "msvc6.h"
#include "game/CPersistenceRegistry.hpp"

using game::simulation::PersistenceRegistryNode;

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
