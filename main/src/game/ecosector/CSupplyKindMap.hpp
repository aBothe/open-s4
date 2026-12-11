/* game/ecosector/CSupplyKindMap.hpp - the std::map of the kind tables that the CBuildingSupplyPriority initializers fill.
   The object is the map itself: a msvc6::Tree (0x10 bytes) at +0, checked against the code of 0x48C6F0 (the clear and
   release part): the header node at +4 (read at 0x48C711 and 0x48C77D), the element count at +0xC (0x48C749, 0x48C789),
   the compare and alloc bytes at +0 and +1 and the multi flag at +8 are not read by 0x48C6F0. One shared nil node for this
   element type (0x779864) with its reference count (0x779860) under std::_Lockit. The element type is not known yet. */
#ifndef S4R_CSUPPLYKINDMAP_HPP
#define S4R_CSUPPLYKINDMAP_HPP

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

struct CSupplyKindMap {
    msvc6::Tree<SupplyKindNode> map;   /* +0x00: the std::map; map.head (+4) is the header node: head->parent is the root,
                                          head->left the first element; map.size (+0xC) is the element count */

    /* 0x48C6F0 (thiscall, no arguments, ret 0): erase all elements, free the header node, release the shared nil node
     * when this was its last user. The map object itself is not freed. */
    void Destroy();
};

static_assert(sizeof(CSupplyKindMap) == 0x10, "CSupplyKindMap is 0x10 bytes");
static_assert(offsetof(CSupplyKindMap, map) + offsetof(msvc6::Tree<SupplyKindNode>, head) == 0x04, "CSupplyKindMap head");
static_assert(offsetof(CSupplyKindMap, map) + offsetof(msvc6::Tree<SupplyKindNode>, size) == 0x0C, "CSupplyKindMap size");

}

/* 0x48C6F0 hook entry (thiscall, ret 0: the object in ECX is the only argument) */
void CC_FASTCALL S4R_CSupplyKindMap_Destroy(void *self);

#endif
