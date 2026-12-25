/* game/buildings/BuildingFootprint.hpp - BuildingFootprint: a record of the table at 0x68CFB0 (0x350 bytes, index 83 * race + building type)
   as the site searches of CBuildingLists read it; only the fields they use are named */
#ifndef S4R_GAME_BUILDINGFOOTPRINT_HPP
#define S4R_GAME_BUILDINGFOOTPRINT_HPP

#include "msvc6.h"
#include "game/buildings/BuildingMaskList.hpp"

namespace game::buildings {

struct BuildingFootprint {
    int8_t           dx;          /* +0x000: the offset of the mask origin from the position */
    int8_t           dy;          /* +0x001 */
    uint8_t          pad002[4];
    uint8_t          byte06;      /* +0x006: when set, the hall search also tests mask310 */
    int8_t           approachCount; /* +0x007: the cells a warrior can attack the building from (name is a guess from
                                       CWarriorBehavior::RateApproachCells) */
    struct Approach {
        int8_t  dx;
        int8_t  dy;
        uint8_t unused;
    } approach[11];               /* +0x008: their offsets from the position; 11 is the room up to +0x02A */
    uint8_t          pad029;
    int8_t           testDx;      /* +0x02A: offset of the cell whose shape the site search tests first */
    int8_t           testDy;      /* +0x02B */
    int32_t          flagX;       /* +0x02C: the first flag word of the type record (DrawRecord::flagX, the base images 0x429930) */
    int32_t          flagY;       /* +0x030: the second one (DrawRecord::flagY) */
    int8_t           minDx;       /* +0x034: the footprint's extent from the position */
    int8_t           maxDx;       /* +0x035 */
    int8_t           minDy;       /* +0x036 */
    int8_t           maxDy;       /* +0x037 */
    uint8_t          pad038;
    int8_t           tradePileCount; /* +0x039: the number of piles of a trading building */
    uint8_t          pad03A[0x1DD - 0x03A];
    uint8_t          byte1DD;     /* +0x1DD: read by the role factory (0x424AF0) */
    uint8_t          pad1DE[0x1F4 - 0x1DE];
    uint8_t          byte1F4;     /* +0x1F4: the argument of the object's virtual slot 6 at the role's base init (0x42A160) */
    uint8_t          pad1F5[0x2C0 - 0x1F5];
    BuildingMaskList byteList2C0; /* +0x2C0: a byte list header (head, begin, end, capacity); cleared by 0x420970 */
    BuildingMaskList siteMask;    /* +0x2D0: the cells that must be free */
    BuildingMaskList heightMask;  /* +0x2E0: the cells whose heights are averaged */
    BuildingMaskList mask2F0;     /* +0x2F0: meaning not known (cleared by 0x420970) */
    BuildingMaskList mask300;     /* +0x300: meaning not known (cleared by 0x420970) */
    BuildingMaskList mask310;     /* +0x310: meaning not known */
    BuildingMaskList mask320;     /* +0x320: meaning not known */
    BuildingMaskList mask330;     /* +0x330: meaning not known (walk 1 of CBuilding, set when byte06 is set) */
    BuildingMaskList mask340;     /* +0x340: meaning not known */

    /* the record of an index in the table at 0x68CFB0 (83 * race + building type, or kind + 83 * race): 0x350 bytes each */
    static BuildingFootprint &At(uint32_t index)
    {
        return reinterpret_cast<BuildingFootprint *>(0x0068CFB0u)[index];
    }
};
static_assert(offsetof(BuildingFootprint, approachCount) == 0x07, "BuildingFootprint::approachCount");
static_assert(offsetof(BuildingFootprint, approach) == 0x08, "BuildingFootprint::approach");
static_assert(offsetof(BuildingFootprint, flagX) == 0x2C, "BuildingFootprint::flagX");
static_assert(offsetof(BuildingFootprint, flagY) == 0x30, "BuildingFootprint::flagY");
static_assert(offsetof(BuildingFootprint, byte1F4) == 0x1F4, "BuildingFootprint::byte1F4");
static_assert(offsetof(BuildingFootprint, siteMask) == 0x2D0, "BuildingFootprint::siteMask");
static_assert(offsetof(BuildingFootprint, mask310) == 0x310, "BuildingFootprint::mask310");
static_assert(offsetof(BuildingFootprint, testDx) == 0x2A, "BuildingFootprint::testDx");
static_assert(offsetof(BuildingFootprint, tradePileCount) == 0x39, "BuildingFootprint::tradePileCount");
static_assert(offsetof(BuildingFootprint, byteList2C0) == 0x2C0, "BuildingFootprint::byteList2C0");
static_assert(offsetof(BuildingFootprint, mask2F0) == 0x2F0, "BuildingFootprint::mask2F0");
static_assert(offsetof(BuildingFootprint, mask340) == 0x340, "BuildingFootprint::mask340");
static_assert(sizeof(BuildingFootprint) == 0x350, "BuildingFootprint is 0x350 bytes");

} /* namespace game::buildings */

#endif
