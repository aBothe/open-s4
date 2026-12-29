/* game/ecosector/supply/SupplyKindTableNil.hpp - SupplyKindTableNil */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDTABLENIL_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDTABLENIL_HPP

#include "msvc6/SharedMapNil.hpp"
#include "msvc6.h"
#include "game/ecosector/supply/SupplyKindTableNode.hpp"

namespace game::ecosector::supply {

/* the shared nil node of the trees of SupplyKindTableNode. The same node as game::persistence::PersistenceMapNil: the map
   of CPersistence is a CSupplyKindTable where CBuildingSupplyPriority uses it. */
struct SupplyKindTableNil {
    static SupplyKindTableNode *&Node() { return reinterpret_cast<SupplyKindTableNode *&>(S4R_SharedMapNil()); }
};

} /* namespace game::ecosector::supply */

#endif
