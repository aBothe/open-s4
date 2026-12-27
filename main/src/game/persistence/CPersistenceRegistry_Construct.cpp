/* game/persistence/CPersistenceRegistry_Construct.cpp - 0x408E60: the constructor of the registry tree (CPersistenceRegistry.hpp).
 * Its caller 0x408610 passes the registry global 0x6829E0 as this; the body is the same instructions as 0x40C560 (the loaded
 * objects map, CLoadedObjectMap_Construct.cpp) with the registry's nil node and count.
 */
#include "msvc6.h"
#include "msvc6_map.h"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/IdTreeConstruct.hpp"

/* 0x408E60 (thiscall, two stack arguments: the first byte's pointer goes to the alloc byte, the second to the compare byte;
   ret 8; returns the tree) */
msvc6::Tree<game::persistence::PersistenceRegistryNode> *CC_THISCALL S4R_PersistenceRegistry_Construct(
    msvc6::Tree<game::persistence::PersistenceRegistryNode> *tree, const uint8_t *firstByte, const uint8_t *secondByte)
{
    msvc6::Tree<game::persistence::PersistenceRegistryNode> *const constructed = game::persistence::ConstructIdTree(
        tree, firstByte, secondByte, game::persistence::PersistenceRegistryNilSlot(),
        game::persistence::PersistenceRegistryNilRefs());
    S4R_NO_TAIL_JUMP();
    return constructed;
}
