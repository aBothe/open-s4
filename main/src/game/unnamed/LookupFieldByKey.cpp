/**
 * @file LookupFieldByKey.cpp
 * @brief game::unnamed::LookupFieldByKey (LookupFieldByKey.hpp): a sorted-list search whose result is a dword of a record.
 */
#include "game/unowned/UnownedObject488750.hpp"
#include "msvc6.h"
#include "game/unnamed/LookupFieldByKey.hpp"

#include "game/ecosector/supply/CSupplyKindTable.hpp"
#include "game/ecosector/supply/SupplyKindTableNil.hpp"

namespace game::unnamed {

/* The object holds a CSupplyKindTable at +4. A kind the table does not have gives 0. Else the kind's map gets the entry
   {secondArgument, 0} unless it has that key, and the priority of the key is returned. */
uint32_t LookupFieldByKey(void *self, uint32_t key, uint32_t secondArgument)
{
    using namespace game::ecosector::supply;

    CSupplyKindTable &table = static_cast<::game::unowned::UnownedObject488750 *>(self)->table;
    const int kind = static_cast<int>(key);

    /* lower_bound of the table (0x48E520 in the exe) */
    SupplyKindTableNode *node = table.map.head;
    for (SupplyKindTableNode *x = table.map.head->parent; x != SupplyKindTableNil::Node();) {
        if (x->value.kind < kind) {
            x = x->right;
        } else {
            node = x;
            x = x->left;
        }
    }
    if (node == table.map.head || kind < node->value.kind)
        return 0;

    /* the insert of the kind's map (0x48D9C0 in the exe, the twin of CSupplyKindMap::Insert) */
    const SupplyKindEntry entry = {static_cast<int>(secondArgument), 0};
    SupplyInsertResult<SupplyKindNode> result;
    table.At(&kind)->Insert(&result, &entry);
    return static_cast<uint32_t>(result.node->value.priority);
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_LookupFieldByKey_488750(void *self, uint32_t key, uint32_t secondArgument)
{
    const uint32_t result = game::unnamed::LookupFieldByKey(self, key, secondArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}
