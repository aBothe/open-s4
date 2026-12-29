/* game/buildings/BuildingInfoMemory.hpp - the building information of BuildingInfo.xml, 0x68CFB0 to 0x6E4F74 in the
 * original, as one block with the original layout: the footprint records, the kind entries and the flag that says they are
 * loaded. */
#ifndef S4R_BUILDINGINFOMEMORY_HPP
#define S4R_BUILDINGINFOMEMORY_HPP

#include <stdint.h>

namespace game::buildings {

struct BuildingInfoMemory {
    static const uint32_t FOOTPRINT_COUNT = 415;

    uint8_t footprints[FOOTPRINT_COUNT * 0x350];   /* 0x68CFB0: BuildingFootprint records */
    uint8_t unknown[8];
    uint8_t kindEntries[235 * 36];                 /* 0x6E2E68: game::roles::KindEntry records */
    uint8_t loaded;                                /* 0x6E4F74 */

    static BuildingInfoMemory &Instance() { alignas(4) static BuildingInfoMemory memory{}; return memory; }
};
static_assert(sizeof(BuildingInfoMemory) == 0x57FC5, "0x68CFB0 to 0x6E4F75");

/* the start of the block as a number, for the field offsets of the original code */
inline uintptr_t BuildingInfoAddress()
{
    return reinterpret_cast<uintptr_t>(&BuildingInfoMemory::Instance());
}

} /* namespace game::buildings */

#endif
