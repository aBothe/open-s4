/**
 * @file SupplyKindTableEntry.cpp
 * @brief SupplyKindTableEntry
 * @details
 *   `Construct` (0x48C9C0, hook): the pair of a key and a copy of a CSupplyKindMap. Boundary: the tree internals of the copy (see `CSupplyKindMap.cpp`).
 */
#include "s4.h"
#include "game/ecosector/supply/SupplyKindTableEntry.hpp"

namespace game::ecosector::supply {

/* 0x48C9C0: the key, then the inlined copy constructor: compare, alloc and multi bytes, a new header, the elements */
SupplyKindTableEntry *SupplyKindTableEntry::Construct(const int *kindIn, const CSupplyKindMap *source)
{
    kind = *kindIn;
    priorities.map.compare = source->map.compare;
    priorities.map.alloc = source->map.alloc;
    priorities.map.multi = source->map.multi;
    priorities.InitHeader();
    priorities.CopyElements(*source);
    return this;
}

}

game::ecosector::supply::SupplyKindTableEntry *CC_THISCALL S4R_SupplyKindTableEntry_Construct(game::ecosector::supply::SupplyKindTableEntry *self,
                                                                                      const int *kind,
                                                                                      const game::ecosector::supply::CSupplyKindMap *source)
{
    return self->Construct(kind, source);
}
