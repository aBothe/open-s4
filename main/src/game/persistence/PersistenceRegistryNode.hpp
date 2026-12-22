/* game/persistence/PersistenceRegistryNode.hpp - a node of the persistence registry (CPersistenceRegistry.hpp) */
#ifndef S4R_GAME_PERSISTENCEREGISTRYNODE_HPP
#define S4R_GAME_PERSISTENCEREGISTRYNODE_HPP

#include "msvc6.h"

namespace game::persistence {

/* the factory of a persistent class: reads the object from the stream (cdecl; returns the new object) */
typedef void *(CC_CDECL *PersistenceFactory)(void *stream);

struct PersistenceRegistryNode {
    PersistenceRegistryNode *left;    /* +0x00 */
    PersistenceRegistryNode *parent;  /* +0x04 */
    PersistenceRegistryNode *right;   /* +0x08 */
    uint32_t                 classId; /* +0x0C: the key (the class id) */
    PersistenceFactory       factory; /* +0x10: the factory the reader calls (the value of the entry) */
};

static_assert(offsetof(PersistenceRegistryNode, classId) == 0x0C, "registry key");
static_assert(offsetof(PersistenceRegistryNode, factory) == 0x10, "registry factory");

} /* namespace game::persistence */

#endif
