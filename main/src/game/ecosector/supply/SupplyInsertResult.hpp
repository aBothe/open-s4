/* game/ecosector/supply/SupplyInsertResult.hpp - SupplyInsertResult: what insert() of the supply maps returns,
   a pair<iterator, bool> (the iterator is the node pointer) */
#pragma once

#include <stdint.h>

namespace game::ecosector::supply {

template <class Node> struct SupplyInsertResult {
    Node    *node;       /* +0x00: the new element, or the one that already has the key */
    uint8_t  inserted;   /* +0x04 */
};

}
