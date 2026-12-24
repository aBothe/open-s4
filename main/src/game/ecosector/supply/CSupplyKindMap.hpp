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
    /* The inlined _Copy of 0x48C9C0 and 0x48CC80 (the same code as the original 0x48E000): fill this empty map with copies of the
       elements of source. */
    void CopyElements(const CSupplyKindMap &source);

    /* 0x48E710 (thiscall, four stack arguments: the result slot out, the node, the parent and the entry; ret 0x10; eax = out):
       the insert at a position of the tree, with the red-black fixup inline. Writes the new node to *out and returns out */
    SupplyKindNode **InsertAt(SupplyKindNode **out, SupplyKindNode *node, SupplyKindNode *parent, const SupplyKindEntry *entry);
    /* 0x48DC00 (thiscall, two stack arguments: the result slot out and the node z; ret 8; eax = out): the tree erase at an iterator with
       the red-black fixup. *out receives the successor of z, taken before the erase; z is freed and the size drops by one */
    SupplyKindNode **Erase(SupplyKindNode **out, SupplyKindNode *node);
    /* 0x48EA90 (stdcall, two stack arguments: the parent node and the colour; ret 8; ecx is not read): a new 0x18-byte node with
       its parent at +4 and its colour at +0x14. The left, right and value fields are left as allocated. */
    static SupplyKindNode *NewNode(SupplyKindNode *parent, int color);
    /* 0x48E0F0 (thiscall, one stack argument: the subtree root; ret 4): erases the subtree, the right parts first, freeing each node */
    void EraseSubtree(SupplyKindNode *node);
    /* 0x48E680 (thiscall, two stack arguments: the source subtree root and the parent node; ret 8): copies the left spine of src
       with each right subtree, links the copies through their left fields from parent and returns the copy of src (nil for a nil src) */
    SupplyKindNode *CopySubtree(SupplyKindNode *src, SupplyKindNode *parent);
    /* 0x48E1E0 (thiscall, the iterator's address in ecx; ret 0; no this): the in-order successor of *it */
    static void IncrementNode(SupplyKindNode **it);
    /* 0x48EAC0 (thiscall, the iterator's address in ecx; ret 0; no this): the in-order predecessor of *it */
    static void DecrementNode(SupplyKindNode **it);
    /* 0x48EA10 (cdecl, one stack argument: the node; ret 0; eax = the leftmost node under it, the walk to the left until the
       left child is the nil sentinel). The map's copy of CSupplyKindTable::Leftmost, on the map's nil (guess: unused by callers
       that were seen). */
    static SupplyKindNode *Leftmost(SupplyKindNode *node);
    /* 0x48E9B0 (thiscall, one stack argument: the node x; ret 4; eax = y, the new subtree root): the left rotation around x, the
       same code as RotateLeftAt of the insert fixup (CSupplyKindMap.cpp). */
    SupplyKindNode *RotateLeft(SupplyKindNode *x);
    /* 0x48EA30 (thiscall, one stack argument: the node x; ret 4; eax = y, the new subtree root): the right rotation around x,
       the mirror of RotateLeft (the same code as RotateRightAt). */
    SupplyKindNode *RotateRight(SupplyKindNode *x);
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

game::ecosector::supply::SupplyKindNode **CC_THISCALL S4R_CSupplyKindMap_InsertAt(game::ecosector::supply::CSupplyKindMap *self,
    game::ecosector::supply::SupplyKindNode **out, game::ecosector::supply::SupplyKindNode *node,
    game::ecosector::supply::SupplyKindNode *parent, const game::ecosector::supply::SupplyKindEntry *entry); /* 0x48E710 (ret 0x10) */
game::ecosector::supply::SupplyKindNode **CC_THISCALL S4R_CSupplyKindMap_Erase(game::ecosector::supply::CSupplyKindMap *self,
    game::ecosector::supply::SupplyKindNode **out, game::ecosector::supply::SupplyKindNode *node); /* 0x48DC00 (ret 8) */
game::ecosector::supply::SupplyKindNode *CC_STDCALL S4R_CSupplyKindMap_NewNode(game::ecosector::supply::SupplyKindNode *parent, int color); /* 0x48EA90 */
void CC_THISCALL S4R_CSupplyKindMap_EraseSubtree(game::ecosector::supply::CSupplyKindMap *self, game::ecosector::supply::SupplyKindNode *node);    /* 0x48E0F0 */
game::ecosector::supply::SupplyKindNode *CC_THISCALL S4R_CSupplyKindMap_CopySubtree(game::ecosector::supply::CSupplyKindMap *self, game::ecosector::supply::SupplyKindNode *src, game::ecosector::supply::SupplyKindNode *parent); /* 0x48E680 */
void CC_FASTCALL S4R_CSupplyKindMap_IncrementNode(game::ecosector::supply::SupplyKindNode **it);  /* 0x48E1E0 */
void CC_FASTCALL S4R_CSupplyKindMap_DecrementNode(game::ecosector::supply::SupplyKindNode **it);  /* 0x48EAC0 */
game::ecosector::supply::SupplyKindNode *CC_CDECL S4R_CSupplyKindMap_Leftmost(game::ecosector::supply::SupplyKindNode *node); /* 0x48EA10 (ret 0) */
game::ecosector::supply::SupplyKindNode *CC_THISCALL S4R_CSupplyKindMap_RotateLeft(game::ecosector::supply::CSupplyKindMap *self,
    game::ecosector::supply::SupplyKindNode *x); /* 0x48E9B0 (ret 4) */
game::ecosector::supply::SupplyKindNode *CC_THISCALL S4R_CSupplyKindMap_RotateRight(game::ecosector::supply::CSupplyKindMap *self,
    game::ecosector::supply::SupplyKindNode *x); /* 0x48EA30 (ret 4) */

#endif
