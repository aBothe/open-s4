/* game/ecosector/SupplyKindTableNil.hpp - SupplyKindTableNil */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDTABLENIL_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDTABLENIL_HPP

#include "msvc6.h"
#include "game/ecosector/SupplyKindTableNode.hpp"

namespace game::ecosector {

/* the shared nil node of the trees of SupplyKindTableNode. The same node as game::simulation::PersistenceMapNil: the map
   of CPersistence is a CSupplyKindTable where CBuildingSupplyPriority uses it. */
struct SupplyKindTableNil {
    static SupplyKindTableNode *&Node() { return GAME_VAR(SupplyKindTableNode *, 0x0077985C); }
};

} /* namespace game::ecosector */

#endif
