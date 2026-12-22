/**
 * @file CBuildingSupplyPriority_Priorities.cpp
 * @brief CBuildingSupplyPriority: reading and changing the priorities (CBuildingSupplyPriority.hpp)
 * @details
 *   Hooks: `BuildingsSuppliedWith` (0x4887F0), `CountBuildingsSuppliedWith` (0x4888D0), `SetPriorities` (0x488990), `ChangePriority` (0x488A60).
 *   The lookups and the tree walk, which the original does through 0x48E520, 0x48E980 and 0x48E240, only read and are written out here.
 *   The original inserts through 0x48D9C0, another instance of the insert that is rebuilt as CSupplyKindMap::Insert.
 *   Selftest against the original code: `tools\test\priority_selftest.py`.
 */
#include "s4.h"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/ecosector/supply/SupplyKindMapNil.hpp"
#include "game/ecosector/supply/SupplyKindTableNil.hpp"

namespace game::ecosector::supply {

namespace {

using Building = game::simulation::BuildingKind;
using Good = game::simulation::GoodKind;

template <class Node> Node *Find(const msvc6::Tree<Node> &tree, const Node *nil, int key)
{
    Node *found = tree.head;
    for (Node *node = tree.head->parent; node != nil;) {
        if (node->value.kind < key) {
            node = node->right;
        } else {
            found = node;
            node = node->left;
        }
    }
    return found != tree.head && !(key < found->value.kind) ? found : nullptr;
}

SupplyKindNode *FindGood(const CSupplyKindMap &row, Good good)
{
    return Find(row.map, SupplyKindMapNil::Node(), static_cast<int>(good));
}

/* the in-order successor; the header node after the last element */
SupplyKindTableNode *Next(SupplyKindTableNode *node)
{
    const SupplyKindTableNode *nil = SupplyKindTableNil::Node();
    if (node->right != nil) {
        node = node->right;
        while (node->left != nil)
            node = node->left;
        return node;
    }
    SupplyKindTableNode *up = node->parent;
    while (node == up->right) {
        node = up;
        up = up->parent;
    }
    return node->right != up ? up : node;
}

/* row[good], created with priority 0 if it is missing */
int &PriorityOf(CSupplyKindMap &row, Good good)
{
    SupplyKindEntry entry = {static_cast<int>(good), 0};
    SupplyInsertResult<SupplyKindNode> result;
    return row.Insert(&result, &entry)->node->value.priority;
}

}

/* 0x4887F0 */
int CBuildingSupplyPriority::BuildingsSuppliedWith(Good good, BuildingSupplyPriority *out)
{
    CSupplyKindTable &table = Table();
    int count = 0;
    for (SupplyKindTableNode *node = table.map.head->left; node != table.map.head; node = Next(node)) {
        CSupplyKindMap &row = node->value.priorities;
        if (!FindGood(row, good))
            continue;
        out->building = static_cast<Building>(node->value.kind);
        out->pad02 = 0;
        out->priority = PriorityOf(row, good);
        ++out;
        ++count;
    }
    return count;
}

/* 0x4888D0 */
int CBuildingSupplyPriority::CountBuildingsSuppliedWith(Good good)
{
    CSupplyKindTable &table = Table();
    int count = 0;
    for (SupplyKindTableNode *node = table.map.head->left; node != table.map.head; node = Next(node))
        if (FindGood(node->value.priorities, good))
            ++count;
    return count;
}

/* 0x488990 */
void CBuildingSupplyPriority::SetPriorities(Good good, const BuildingSupplyPriority *in)
{
    CSupplyKindTable &table = Table();
    for (SupplyKindTableNode *node = table.map.head->left; node != table.map.head; node = Next(node))
        if (SupplyKindNode *entry = FindGood(node->value.priorities, good))
            entry->value.priority = (in++)->priority;
}

/* 0x488A60 */
void CBuildingSupplyPriority::ChangePriority(Good good, Building building, int change)
{
    CSupplyKindTable &table = Table();
    int key = static_cast<int>(building);
    if (!Find(table.map, SupplyKindTableNil::Node(), key))
        return;
    CSupplyKindMap &row = *table.At(&key);
    int priority = static_cast<int>(static_cast<uint32_t>(PriorityOf(row, good)) + static_cast<uint32_t>(change));
    if (priority < 0)
        priority = 0;
    else if (priority > 100)
        priority = 100;
    PriorityOf(row, good) = priority;
}

}

using game::ecosector::supply::BuildingSupplyPriority;
using game::ecosector::supply::CBuildingSupplyPriority;
using game::simulation::BuildingKind;
using game::simulation::GoodKind;

int CC_THISCALL S4R_CBuildingSupplyPriority_BuildingsSuppliedWith(CBuildingSupplyPriority *self, GoodKind good, BuildingSupplyPriority *out)
{
    return self->BuildingsSuppliedWith(good, out);
}

int CC_THISCALL S4R_CBuildingSupplyPriority_CountBuildingsSuppliedWith(CBuildingSupplyPriority *self, GoodKind good)
{
    return self->CountBuildingsSuppliedWith(good);
}

void CC_THISCALL S4R_CBuildingSupplyPriority_SetPriorities(CBuildingSupplyPriority *self, GoodKind good, const BuildingSupplyPriority *in)
{
    self->SetPriorities(good, in);
}

void CC_THISCALL S4R_CBuildingSupplyPriority_ChangePriority(CBuildingSupplyPriority *self, GoodKind good, int building, int change)
{
    self->ChangePriority(good, static_cast<game::simulation::BuildingKind>(building), change);
}
