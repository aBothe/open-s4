/* game/ecosector/CSupplyKindMap.hpp - the std::map of the kind tables that the CBuildingSupplyPriority initializers fill
   (a guess from the code of 0x48C6F0, the map's clear and release part): the MSVC6 _Tree layout, the header node at +4,
   the element count at +0xC, one shared nil node for this element type (0x779864) with its reference count (0x779860)
   under std::_Lockit. The element type is not known yet; the offsets +0 and +8 are not used by 0x48C6F0. */
#ifndef S4R_CSUPPLYKINDMAP_HPP
#define S4R_CSUPPLYKINDMAP_HPP

#include "msvc6.h"
#include "msvc6_map.h"

namespace game::ecosector {

struct CSupplyKindMap {
    /* the shared nil node of this map's element type (0x779864) and its reference count (0x779860) */
    static msvc6::TreeNode<msvc6::Opaque<0x10>> *&Nil() { return GAME_VAR(msvc6::TreeNode<msvc6::Opaque<0x10>> *, 0x00779864); }
    static int &NilRefs() { return GAME_VAR(int, 0x00779860); }

    uint32_t          pad0;      /* +0x00: not used by 0x48C6F0 */
    msvc6::TreeNode<msvc6::Opaque<0x10>>  *head;      /* +0x04: the header node (0x24 bytes): head->parent is the root, head->left the first element */
    uint8_t           byte8;     /* +0x08: not used by 0x48C6F0 */
    uint8_t           pad9[3];
    unsigned          size;      /* +0x0C: element count */

    /* 0x48C6F0 (thiscall, no arguments, ret 0): erase all elements, free the header node, release the shared nil node
     * when this was its last user. The map object itself is not freed. */
    void Destroy();
};

static_assert(offsetof(CSupplyKindMap, head) == 0x04, "CSupplyKindMap::head");
static_assert(offsetof(CSupplyKindMap, size) == 0x0C, "CSupplyKindMap::size");
static_assert(sizeof(CSupplyKindMap) == 0x10, "CSupplyKindMap is 0x10 bytes");

}

/* 0x48C6F0 hook entry (thiscall, ret 0: the object in ECX is the only argument) */
void CC_FASTCALL S4R_CSupplyKindMap_Destroy(void *self);

#endif
