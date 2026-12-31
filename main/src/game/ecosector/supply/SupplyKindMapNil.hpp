/* game/ecosector/supply/SupplyKindMapNil.hpp - SupplyKindMapNil */
#pragma once

#include "game/ecosector/supply/SupplyKindNode.hpp"

namespace game::ecosector::supply {

/* the shared nil node of the trees of SupplyKindNode (0x779864) and its reference count (0x779860) */
struct SupplyKindMapNil {
    static SupplyKindNode *&Node() { static SupplyKindNode * value{}; return value; }
    static int &Refs() { static int value{}; return value; }
};

} /* namespace game::ecosector::supply */
