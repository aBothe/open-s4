/* game/ecosector/supply/CSupplyKindTable.hpp - CSupplyKindTable (name is a guess): a std::map<int, map<int, int>>, the map at +4
   of CBuildingSupplyPriority (CPersistence::map). Same msvc6::Tree layout as CSupplyKindMap, with nodes of 0x24 bytes. */
#ifndef S4R_CSUPPLYKINDTABLE_HPP
#define S4R_CSUPPLYKINDTABLE_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "game/ecosector/supply/CSupplyKindMap.hpp"
#include "game/ecosector/supply/SupplyInsertResult.hpp"
#include "game/ecosector/supply/SupplyKindTableNode.hpp"

namespace game::ecosector::supply {

struct CSupplyKindTable {
    msvc6::Tree<SupplyKindTableNode> map;   /* +0x00 */

    /* 0x48C8C0 (thiscall, ret 8): insert(const value_type &); fills and returns *result */
    SupplyInsertResult<SupplyKindTableNode> *Insert(SupplyInsertResult<SupplyKindTableNode> *result,
                                                    const SupplyKindTableEntry *entry);
    /* 0x48C370 (thiscall, ret 4): operator[](const int &): the map of the kind, inserted empty if it is missing */
    CSupplyKindMap *At(const int *kind);
    /* 0x49E120 (thiscall, no arguments; ret 0): the destructor body of the table (erases every node, frees the head, releases the nil) */
    void Destroy();
    /* 0x48D080 (thiscall, ret 8; eax = result): the _Tree::insert of the table with the rebalancing inline (the second copy of insert,
       called by At). Fills *result and returns it */
    SupplyInsertResult<SupplyKindTableNode> *InsertBalanced(SupplyInsertResult<SupplyKindTableNode> *result,
                                                            const SupplyKindTableEntry *entry);

    /* 0x48E5B0 (cdecl, one argument; ret 0): the node of the tree under node whose left child is the nil sentinel (the
       leftmost node; node itself when its left child is nil) */
    static SupplyKindTableNode *Leftmost(SupplyKindTableNode *node);

    /* 0x48E240 (thiscall, the iterator's address in ecx; ret 0; no this): the in-order successor of *it */
    static void IncrementNode(SupplyKindTableNode **it);
    /* 0x48EB20 (thiscall, the iterator's address in ecx; ret 0; no this): the in-order predecessor of *it */
    static void DecrementNode(SupplyKindTableNode **it);
};

static_assert(sizeof(CSupplyKindTable) == 0x10, "CSupplyKindTable is 0x10 bytes");

}

/* hook entries */
game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *CC_THISCALL S4R_CSupplyKindTable_Insert(
    game::ecosector::supply::CSupplyKindTable *self, game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *result,
    const game::ecosector::supply::SupplyKindTableEntry *entry);                                                     /* 0x48C8C0 */
game::ecosector::supply::CSupplyKindMap *CC_THISCALL S4R_CSupplyKindTable_At(game::ecosector::supply::CSupplyKindTable *self, const int *kind); /* 0x48C370 */
game::ecosector::supply::SupplyKindTableNode *CC_CDECL S4R_CSupplyKindTable_Leftmost(game::ecosector::supply::SupplyKindTableNode *node); /* 0x48E5B0 */

void CC_FASTCALL S4R_CSupplyKindTable_IncrementNode(game::ecosector::supply::SupplyKindTableNode **it); /* 0x48E240 */
void CC_FASTCALL S4R_CSupplyKindTable_DecrementNode(game::ecosector::supply::SupplyKindTableNode **it); /* 0x48EB20 */
void CC_THISCALL S4R_CSupplyKindTable_Destroy(game::ecosector::supply::CSupplyKindTable *self); /* 0x49E120 (ret 0) */
game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *CC_THISCALL S4R_CSupplyKindTable_InsertBalanced(
    game::ecosector::supply::CSupplyKindTable *self, game::ecosector::supply::SupplyInsertResult<game::ecosector::supply::SupplyKindTableNode> *result,
    const game::ecosector::supply::SupplyKindTableEntry *entry); /* 0x48D080 (ret 8) */

#endif
