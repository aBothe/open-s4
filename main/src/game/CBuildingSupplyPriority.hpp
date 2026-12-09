/*
 * CBuildingSupplyPriority.hpp - CBuildingSupplyPriority (RTTI vtable 0x5D68D4, constructor 0x488090, not rebuilt yet).
 * The constructor stores the kind (0..4) and dispatches to one initializer through a jump table at 0x4881A4:
 * kind 0 -> 0x4892A0, kind 1 -> 0x489970, kind 2 -> 0x48A290, kind 3 -> none, kind 4 -> 0x48AAF0.
 * The object holds a tree (an MSVC6 std::map header, _Tree) at +4 that the initializers fill: the constructor sets
 * +8 (head) and +0x10 (size). The fields in between are the compare/allocator bytes and a flag, named after the
 * constructor's stores (no meaning known).
 */
#ifndef S4R_CBUILDINGSUPPLYPRIORITY_HPP
#define S4R_CBUILDINGSUPPLYPRIORITY_HPP

#include "msvc6.h"

namespace game {

class CBuildingSupplyPriority {
public:
    void     *vtable;        /* +0x00: the vtable 0x5D68D4 (set by the constructor) */
    uint8_t   treeCompare;   /* +0x04: the tree's comparator byte (the constructor stores a garbage byte) */
    uint8_t   treeAlloc;     /* +0x05: the tree's allocator byte */
    uint8_t   pad06[2];      /* +0x06 */
    void     *treeHead;      /* +0x08: the tree head node (set by the constructor) */
    uint8_t   treeFlag;      /* +0x0C: set to 0 by the constructor */
    uint8_t   pad0D[3];      /* +0x0D */
    uint32_t  treeSize;      /* +0x10: the element count (0 after the constructor) */
};

static_assert(sizeof(CBuildingSupplyPriority) == 0x14, "CBuildingSupplyPriority size");
static_assert(offsetof(CBuildingSupplyPriority, vtable) == 0x00, "vtable");
static_assert(offsetof(CBuildingSupplyPriority, treeCompare) == 0x04, "treeCompare");
static_assert(offsetof(CBuildingSupplyPriority, treeHead) == 0x08, "treeHead");
static_assert(offsetof(CBuildingSupplyPriority, treeFlag) == 0x0C, "treeFlag");
static_assert(offsetof(CBuildingSupplyPriority, treeSize) == 0x10, "treeSize");

}

/* the kind initializers (fastcall: the object in ECX, no other arguments; the original is thiscall with ret 0) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitKind0(void *self);  /* 0x4892A0 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitKind1(void *self);  /* 0x489970 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitKind2(void *self);  /* 0x48A290 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitKind4(void *self);  /* 0x48AAF0 */

#endif
