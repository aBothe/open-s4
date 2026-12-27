/* game/persistence/CLoadedObjectMap_Construct.cpp - 0x40C560: the constructor of the tree of CLoadedObjectMap (0x682A08 is its
 * global; the caller 0x40BF60 passes it as this). The body is the same instructions as 0x408E60 (the registry,
 * CPersistenceRegistry_Construct.cpp) with the nil node and count of this node type (0x682A20, 0x682A1C).
 */
#include "msvc6.h"
#include "msvc6_map.h"
#include "game/persistence/CLoadedObjectMap.hpp"
#include "game/persistence/IdTreeConstruct.hpp"

/* 0x40C560 (thiscall, two stack arguments: the first byte's pointer goes to the alloc byte, the second to the compare byte;
   ret 8; returns the tree) */
msvc6::Tree<game::persistence::CLoadedObjectMap::Node> *CC_THISCALL S4R_CLoadedObjectMap_ConstructTree(
    msvc6::Tree<game::persistence::CLoadedObjectMap::Node> *tree, const uint8_t *firstByte, const uint8_t *secondByte)
{
    msvc6::Tree<game::persistence::CLoadedObjectMap::Node> *const constructed = game::persistence::ConstructIdTree(
        tree, firstByte, secondByte, game::persistence::CLoadedObjectMap::NilSlot(),
        game::persistence::CLoadedObjectMap::NilRefs());
    S4R_NO_TAIL_JUMP();
    return constructed;
}
