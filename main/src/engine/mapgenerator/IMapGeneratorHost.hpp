/*
 * IMapGeneratorHost.hpp - the host object the random-map exports of MapGenerator.dll receive as their first argument.
 * The game's implementation is CMapGeneratorHost (main/src/game/CMapGeneratorHost.hpp, vtable 0x5E8DF8).
 * Slots follow the DLL's calls: the order of the virtuals below is the vtable order (slot n = n * 4 bytes).
 * Slot 6 is not called by the exports; its signature is unknown and it is kept as a placeholder.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_IMAPGENERATORHOST_HPP
#define S4R_ENGINE_MAPGENERATOR_IMAPGENERATORHOST_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class IMapGeneratorHost {
public:
    virtual int32_t Slot0() = 0;                                          /* slot 0: returns 2 in CMapGeneratorHost */
    virtual void Init(uint32_t value) = 0;                                /* slot 1 (thiscall, ret 4): called with 0x200 */
    virtual void MarkCellsByKindTable() = 0;                              /* slot 2 */
    virtual int32_t Side() = 0;                                           /* slot 3: the map side (CMapGeneratorHost field 0D0) */
    virtual void *PrimaryGrid() = 0;                                      /* slot 4: the primary grid (field 138) */
    virtual void *SecondaryGrid() = 0;                                    /* slot 5: the secondary grid (field 13C) */
    virtual void Placeholder6() = 0;                                      /* slot 6: not used by the exports, signature unknown */
    virtual void SetTablePair(int32_t index, int32_t valueA, int32_t valueB) = 0; /* slot 7 (thiscall, ret 0xC) */
    virtual int32_t ReturnFalse() = 0;                                    /* slot 8 */
    virtual ~IMapGeneratorHost() {}                                       /* slot 9: scalar deleting destructor */
};

} // namespace mapgenerator
} // namespace engine

#endif
