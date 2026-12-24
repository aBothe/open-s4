/* game/persistence/CPersistenceRegistry.hpp - the registry of the persistent classes by class id (a guess: no RTTI class).
   Its tree object is at 0x6829E0 (msvc6::Tree layout: head at +4 = 0x6829E4, size at +0xC); its nil node is the
   pointer at 0x6829F8. The node has the class id (uint32) at +0xC, where the generic map nodes keep padding. */
#ifndef S4R_CPERSISTENCEREGISTRY_HPP
#define S4R_CPERSISTENCEREGISTRY_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "game/persistence/PersistenceRegistryNode.hpp"

namespace game::persistence {

/* the registry tree object (global at 0x6829E0) and its nil node (the pointer at 0x6829F8) */
inline msvc6::Tree<PersistenceRegistryNode> &PersistenceRegistry()
{
    return *reinterpret_cast<msvc6::Tree<PersistenceRegistryNode> *>(0x006829E0);
}

inline PersistenceRegistryNode *PersistenceRegistryNil()
{
    return *reinterpret_cast<PersistenceRegistryNode **>(0x006829F8);
}

/* 0x409770 (cdecl, no arguments; ret 0): registers the persistent classes, once (CPersistenceRegistry_Register.cpp) */
void RegisterClasses();

}

void CC_CDECL S4R_PersistenceRegistry_RegisterClasses(); /* 0x409770 */

/* 0x4095F0 (thiscall, one argument: a pointer to the class id; ret 4): the lower bound of the id in the registry:
   the first node whose id is not less than the key, or the head when none is. */
game::persistence::PersistenceRegistryNode *CC_THISCALL S4R_PersistenceRegistry_LowerBound(
    msvc6::Tree<game::persistence::PersistenceRegistryNode> *tree, const uint32_t *key);

/* 0x4088D0 (cdecl, one argument: the input stream; ret 0): reads a class id from the stream, finds its entry in the
   registry and calls the entry's factory with the stream. Throws (the original's two exception objects) when the stream
   has failed or the id is not in the registry (game/persistence/CPersistenceRegistry.cpp). */
void *CC_CDECL S4R_PersistenceRegistry_ReadObject(void *stream);

#endif
