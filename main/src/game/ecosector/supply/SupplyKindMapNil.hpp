/* game/ecosector/supply/SupplyKindMapNil.hpp - SupplyKindMapNil */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDMAPNIL_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDMAPNIL_HPP

#include "msvc6.h"
#include "game/ecosector/supply/SupplyKindNode.hpp"

namespace game::ecosector::supply {

/* the shared nil node of the trees of SupplyKindNode (0x779864) and its reference count (0x779860) */
struct SupplyKindMapNil {
    static SupplyKindNode *&Node() { return GAME_VAR(SupplyKindNode *, 0x00779864u); }
    static int &Refs() { return GAME_VAR(int, 0x00779860u); }
};

} /* namespace game::ecosector::supply */

#endif
