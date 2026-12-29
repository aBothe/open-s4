/*
 * IMapGeneratorHost.hpp - the host object the random-map exports of MapGenerator.dll receive as their first argument.
 * The game's implementation is CMapGeneratorHost (main/src/game/CMapGeneratorHost.hpp, exe vtable 0x5E8DF8).
 * Slots follow the exe's vtable (slot n = n * 4 bytes); the DLL calls them through the object's vptr, so the order of the
 * virtuals below is the order that must not change. Each signature is the one of the exe's body (its ret N):
 *   slot 0 0x4F16E0 (ret 4), slot 1 0x4F1860 (ret 4), slot 2 0x4F1930 (ret 0), slot 3 0x4F16F0, slot 4 0x4F1700,
 *   slot 5 0x4F1710, slot 6 0x4F1990 (ret 0xC, returns al), slot 7 0x4F1C30 (ret 0xC), slot 8 0x4F1720 (returns al),
 *   slot 9 0x4F1730 (ret 4, the scalar deleting destructor).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_IMAPGENERATORHOST_HPP
#define S4R_ENGINE_MAPGENERATOR_IMAPGENERATORHOST_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class IMapGeneratorHost {
public:
    virtual int32_t Slot0(int32_t unused) = 0;                             /* slot 0: returns 2 in CMapGeneratorHost */
    virtual int32_t Init(uint32_t unused) = 0;                             /* slot 1: sizes the cell arrays, returns the count */
    virtual void MarkCellsByKindTable() = 0;                               /* slot 2 */
    virtual int32_t Side() = 0;                                            /* slot 3: the map side in cells */
    virtual void *PrimaryGrid() = 0;                                       /* slot 4: the primary cell array */
    virtual void *SecondaryGrid() = 0;                                     /* slot 5: the secondary cell array */
    virtual bool TryPlaceKind(uint32_t x, uint32_t y, uint32_t kind) = 0; /* slot 6 */
    virtual void SetTablePair(int32_t index, int32_t valueA, int32_t valueB) = 0; /* slot 7 */
    virtual bool ReturnFalse() = 0;                                        /* slot 8 */
    virtual IMapGeneratorHost *ScalarDeletingDtor(uint32_t flags) = 0;    /* slot 9: returns this; frees the object when bit 0 is set */
};

} // namespace mapgenerator
} // namespace engine

#endif
