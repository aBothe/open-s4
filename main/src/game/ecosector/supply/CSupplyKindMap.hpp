/* game/ecosector/supply/CSupplyKindMap.hpp - CSupplyKindMap (name is a guess): the std::map<int, int> that the
   CBuildingSupplyPriority initializers fill. The object is the map itself: a msvc6::Tree (0x10 bytes) at +0 with nodes of
   0x18 bytes (SupplyKindNode). One shared nil node for this element type (0x779864) with its reference count (0x779860)
   under std::_Lockit. */
#ifndef S4R_CSUPPLYKINDMAP_HPP
#define S4R_CSUPPLYKINDMAP_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "game/ecosector/supply/SupplyInsertResult.hpp"
#include "game/ecosector/supply/SupplyKindNode.hpp"

namespace game::ecosector::supply {

struct CSupplyKindMap {
    msvc6::Tree<SupplyKindNode> map;   /* +0x00: the std::map; map.head (+4) is the header node: head->parent is the root,
                                          head->left the first element; map.size (+0xC) is the element count */

    /* 0x48CC50 (thiscall, ret 0xC): map(compare, multi, alloc); returns this */
    CSupplyKindMap *Construct(const uint8_t *alloc, uint8_t multi, const uint8_t *compare);
    /* 0x48C520 (thiscall, ret 8): map(compare, alloc), not a multimap; returns this */
    CSupplyKindMap *ConstructUnique(const uint8_t *alloc, const uint8_t *compare);
    /* 0x48C6F0 (thiscall, no arguments, ret 0): erase all elements, free the header node, release the shared nil node
     * when this was its last user. The map object itself is not freed. */
    void Destroy();
    /* 0x48CB60 (thiscall, ret 8): insert(const value_type &); fills and returns *result */
    SupplyInsertResult<SupplyKindNode> *Insert(SupplyInsertResult<SupplyKindNode> *result, const SupplyKindEntry *entry);
    /* 0x48C5D0 (thiscall, ret 4): operator[](const int &): the priority of the kind, inserted as 0 if it is missing */
    int *At(const int *kind);
    /* 0x48CC80 (thiscall, ret 4): operator=(const map &); returns this */
    CSupplyKindMap *Assign(const CSupplyKindMap *source);

    /* The inlined _Init of 0x48C520 and 0x48C9C0 (the same code as the original 0x48E130): take a reference on the nil
       node and allocate an empty header node. */
    void InitHeader();
    /* The inlined _Copy of 0x48C9C0 and 0x48CC80: fill this empty map with copies of the elements of source. */
    void CopyElements(const CSupplyKindMap &source);
};

static_assert(sizeof(CSupplyKindMap) == 0x10, "CSupplyKindMap is 0x10 bytes");
static_assert(offsetof(CSupplyKindMap, map) + offsetof(msvc6::Tree<SupplyKindNode>, head) == 0x04, "CSupplyKindMap head");
static_assert(offsetof(CSupplyKindMap, map) + offsetof(msvc6::Tree<SupplyKindNode>, size) == 0x0C, "CSupplyKindMap size");

}

/* hook entries */
void CC_FASTCALL S4R_CSupplyKindMap_Destroy(void *self);   /* 0x48C6F0: ret 0, the object in ECX is the only argument */
game::ecosector::supply::CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_Construct(game::ecosector::supply::CSupplyKindMap *self,
    const uint8_t *alloc, uint32_t multi, const uint8_t *compare);                        /* 0x48CC50 */
game::ecosector::supply::CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_ConstructUnique(game::ecosector::supply::CSupplyKindMap *self,
    const uint8_t *alloc, const uint8_t *compare);                                        /* 0x48C520 */
game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindNode> *CC_THISCALL S4R_CSupplyKindMap_Insert(
    game::ecosector::supply::CSupplyKindMap *self, game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindNode> *result,
    const game::ecosector::supply::SupplyKindEntry *entry);                                       /* 0x48CB60 */
int *CC_THISCALL S4R_CSupplyKindMap_At(game::ecosector::supply::CSupplyKindMap *self, const int *kind);   /* 0x48C5D0 */
game::ecosector::supply::CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_Assign(game::ecosector::supply::CSupplyKindMap *self,
    const game::ecosector::supply::CSupplyKindMap *source);                                       /* 0x48CC80 */

#endif
