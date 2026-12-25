/**
 * @file CSupplyKindMapCopy.cpp
 * @brief the copy constructor of CSupplyKindMap (0x48CF00): the listing copies the bytes +0, +1 and +8 of the source (compare,
 *        alloc, multi), allocates the header node with the shared nil node (InitHeader, 0x48E130), then copies the elements
 *        (CopyElements, 0x48E000) and returns this in eax.
 */

#include "game/ecosector/supply/CSupplyKindMapCopy.hpp"

using game::ecosector::supply::CSupplyKindMap;

/* 0x48CF00 (thiscall, one stack argument: the source map; ret 4; returns this) */
CSupplyKindMap *CC_THISCALL S4R_CSupplyKindMap_CopyConstruct(CSupplyKindMap *self, const CSupplyKindMap *source)
{
    self->map.compare = source->map.compare;
    self->map.alloc = source->map.alloc;
    self->map.multi = source->map.multi;
    self->InitHeader();
    self->CopyElements(*source);
    return self;
}
