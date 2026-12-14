/* game/ecosector/SupplyKindMapNil.hpp - SupplyKindMapNil */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDMAPNIL_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDMAPNIL_HPP

#include "msvc6.h"
#include "msvc6_map.h"

namespace game::ecosector {

/* the element type of this map is not known yet: 0x10 bytes of content (a node is 0x24 bytes) */
typedef msvc6::TreeNode<msvc6::Opaque<0x10>> SupplyKindNode;
/* the shared nil node of this map's element type (0x779864) and its reference count (0x779860) */
struct SupplyKindMapNil {
    static SupplyKindNode *&Node() { return GAME_VAR(SupplyKindNode *, 0x00779864); }
    static int &Refs() { return GAME_VAR(int, 0x00779860); }
};

} /* namespace game::ecosector */

#endif
