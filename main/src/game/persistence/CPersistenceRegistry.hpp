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
    alignas(4) static uint8_t storage[0x10];
    return *reinterpret_cast<msvc6::Tree<PersistenceRegistryNode> *>(storage);
}

/* the nil node itself (written by the tree constructor) and its reference count (under _Lockit) */
inline PersistenceRegistryNode *&PersistenceRegistryNilSlot()
{
    static PersistenceRegistryNode *nil;
    return nil;
}

inline int &PersistenceRegistryNilRefs()
{
    static int references;
    return references;
}

inline PersistenceRegistryNode *PersistenceRegistryNil()
{
    return PersistenceRegistryNilSlot();
}

/* the id handed out to a class registered with id 0: post-increment (a guess from 0x408770; the global has no RTTI name) */
inline uint32_t &NextFreeClassId()
{
    static uint32_t id = 1; /* 0x006267B4 */
    return id;
}

/* 1 once RegisterClasses has run (0x6829FE) */
inline uint8_t &ClassesRegistered()
{
    static uint8_t registered;
    return registered;
}

/* 0x408770 (cdecl; three stack arguments: the class's id variable, its factory, the id (0: the next free one)): inserts or
   overwrites the registry entry of the id and stores the id in the id variable (CPersistenceRegistry_Register.cpp) */
void RegisterClass(uint32_t *idVariable, void *factory, uint32_t id);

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

/* 0x408E60 (thiscall, two stack arguments: pointers to the alloc byte and the compare byte; ret 8; returns the tree):
   the constructor of the registry tree (CPersistenceRegistry_Construct.cpp) */
msvc6::Tree<game::persistence::PersistenceRegistryNode> *CC_THISCALL S4R_PersistenceRegistry_Construct(
    msvc6::Tree<game::persistence::PersistenceRegistryNode> *tree, const uint8_t *firstByte, const uint8_t *secondByte);

/* 0x408770 (cdecl, three stack arguments; plain ret): game::persistence::RegisterClass */
void CC_CDECL S4R_PersistenceRegistry_Register(uint32_t *idVariable, void *factory, uint32_t id);

#endif
