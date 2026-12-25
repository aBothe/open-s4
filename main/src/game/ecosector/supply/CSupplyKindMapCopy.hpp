/* game/ecosector/supply/CSupplyKindMapCopy.hpp - the copy constructor of CSupplyKindMap (0x48CF00), see CSupplyKindMapCopy.cpp */
#ifndef S4R_GAME_ECOSECTOR_SUPPLY_CSUPPLYKINDMAPCOPY_HPP
#define S4R_GAME_ECOSECTOR_SUPPLY_CSUPPLYKINDMAPCOPY_HPP

#include "msvc6.h"
#include "game/ecosector/supply/CSupplyKindMap.hpp"

/* 0x48CF00 (thiscall, one stack argument: the source map; ret 4; returns this): the compare, alloc and multi bytes of the source
   are copied, then InitHeader and CopyElements (the same steps as the original's std::map copy constructor) */
game::ecosector::supply::CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_CopyConstruct(
    game::ecosector::supply::CSupplyKindMap *self, const game::ecosector::supply::CSupplyKindMap *source);

#endif
