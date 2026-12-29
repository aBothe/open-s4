/* game/persistence/PersistenceMapNil.hpp - PersistenceMapNil */
#ifndef S4R_GAME_PERSISTENCEMAPNIL_HPP
#define S4R_GAME_PERSISTENCEMAPNIL_HPP

#include "msvc6/SharedMapNil.hpp"
#include "msvc6.h"
#include "msvc6_map.h"

namespace game::persistence {

/* A node of the map of this base as bytes (0x24 bytes). CBuildingSupplyPriority uses the map as a
   game::ecosector::supply::CSupplyKindTable, whose SupplyKindTableNode has the typed layout (the key is at +0x0C). */
typedef msvc6::TreeNode<msvc6::Opaque<0x10>> PersistenceMapNode;
/* The shared nil node of the maps of this base (0x77985C): the first constructed object allocates it; the original names
   it as the list head. Its reference count (0x779858) is incremented under _Lockit. */
struct PersistenceMapNil {
    static PersistenceMapNode *&Node() { return reinterpret_cast<PersistenceMapNode *&>(S4R_SharedMapNil()); }
    static int &Refs() { static int value{}; return value; }
};

} /* namespace game::persistence */

#endif
