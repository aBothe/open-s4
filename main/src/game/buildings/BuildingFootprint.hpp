/* game/buildings/BuildingFootprint.hpp - BuildingFootprint: a record of the table at 0x68CFB0 (0x350 bytes, index 83 * race + building
   type) as the site searches of CBuildingLists read it, and as the building info loader 0x420B50 fills it (LoadBuildingInfoXml.cpp).
   Fields that only the loader writes are named after their XML names; the arrays that overlap each other (piles, settlers, patches,
   trigger jobs) are reached through accessors that index the bytes of the record, as the original does. */
#ifndef S4R_GAME_BUILDINGFOOTPRINT_HPP
#define S4R_GAME_BUILDINGFOOTPRINT_HPP

#include "game/buildings/BuildingInfoMemory.hpp"
#include "msvc6.h"
#include "game/buildings/BuildingMaskList.hpp"
#include "game/buildings/BuildingPileRecord.hpp"
#include "game/buildings/BuildingSettlerRecord.hpp"
#include "game/buildings/BuildingPatchRecord.hpp"

namespace game::buildings {

struct BuildingFootprint {
    int8_t           dx;          /* +0x000: the offset of the mask origin from the position (XML iHotSpotX) */
    int8_t           dy;          /* +0x001 (XML iHotSpotY) */
    uint8_t          stoneCost;   /* +0x002 (XML stone) */
    uint8_t          boardsCost;  /* +0x003 (XML boards) */
    uint8_t          goldCost;    /* +0x004 (XML gold) */
    uint8_t          lineCount;   /* +0x005 (XML lines): the number of entries of the position lists */
    uint8_t          isWaterKind;      /* +0x006: when set, the hall search also tests mask310 (set for the water kinds) */
    int8_t           approachCount; /* +0x007: the cells a warrior can attack the building from (XML builderNumber; the name is a guess
                                       from CWarriorBehavior::RateApproachCells) */
    struct Approach {
        int8_t  dx;
        int8_t  dy;
        uint8_t direction;        /* XML dir */
    };
    Approach         approach[10]; /* +0x008: builder approaches (only 10 fit before the flag fields; the loader writes more than
                                       that into the flag fields as the original does) */
    uint8_t          flagPointX;  /* +0x026: XML flag.xOffset */
    uint8_t          flagPointY;  /* +0x027: XML flag.yOffset */
    uint8_t          doorX;       /* +0x028: XML door.xOffset */
    uint8_t          doorY;       /* +0x029: XML door.yOffset */
    int8_t           testDx;      /* +0x02A: offset of the cell whose shape the site search tests first (XML workingpos.xOffset) */
    int8_t           testDy;      /* +0x02B (XML workingpos.yOffset) */
    int32_t          flagX;       /* +0x02C: the first flag word of the type record (DrawRecord::flagX, the base images 0x429930);
                                       the loader fills it from XML miniflag.xOffset */
    int32_t          flagY;       /* +0x030: the second one (DrawRecord::flagY); XML miniflag.yOffset */
    int8_t           minDx;       /* +0x034: the footprint's extent from the position (XML bitBoundingRect.minX) */
    int8_t           maxDx;       /* +0x035 (maxX) */
    int8_t           minDy;       /* +0x036 (minY) */
    int8_t           maxDy;       /* +0x037 (maxY) */
    uint8_t          maxReach;    /* +0x038: the largest distance of a cell of the site masks (computed by the loader, the formula is
                                       in LoadBuildingInfoXml.cpp) */
    int8_t           tradePileCount; /* +0x039: the number of piles of a trading building (XML pileNumber); the piles follow at +0x3C */
    uint8_t          pad03A[0x03C - 0x03A];
    BuildingPileRecord piles[10];           /* +0x03C: the piles */
    uint8_t          settlerNumber;         /* +0x0DC: XML settlerNumber */
    uint8_t          nonTopSettlerCount;    /* +0x0DD: the settlers whose top is not set */
    uint8_t          topSettlerCount;       /* +0x0DE: the settlers whose top is set */
    uint8_t          firstTopSettlerIndex;  /* +0x0DF: the index of the first top settler; 0xFF when there is none */
    BuildingSettlerRecord settlers[21];    /* +0x0E0: the settlers */
    uint8_t          patchSettlerSlot;      /* +0x1DC: XML patchSettlerSlot */
    uint8_t          kind;     /* +0x1DD: the kind of the building (ValueByName of XML kind); read by the role factory (0x424AF0) */
    uint8_t          inhabitant;  /* +0x1DE: XML inhabitant: zero when the text is "true", else slot8 of it */
    uint8_t          tool;        /* +0x1DF: slot8 of XML tool */
    uint8_t          productionDelay; /* +0x1E0: XML productiondelay, clamped to 0..255 */
    uint8_t          searchType;  /* +0x1E1: ValueByName of XML searchType */
    uint8_t          pad1E2[2];
    int32_t          influenceRadius;     /* +0x1E4 */
    int32_t          explorerRadius;      /* +0x1E8 */
    int32_t          workingAreaRadius;   /* +0x1EC */
    int32_t          dummyValue;          /* +0x1F0: XML dummyValue (the meaning is not known) */
    uint8_t          hitpoints;     /* +0x1F4: hit points (XML Hitpoints halved; the fallback from the costs when that is zero): the
                                       argument of the object's virtual slot 6 at the role's base init (0x42A160) */
    uint8_t          armor;       /* +0x1F5: XML Armor */
    uint8_t          pad1F6[2];
    BuildingPatchRecord patches[10];        /* +0x1F8: the patches */
    uint32_t         triggerJobs[10];       /* +0x298: the trigger job of a slot */
    BuildingMaskList byteList2C0; /* +0x2C0: a byte list header (head, begin, end, capacity); the animation lists; cleared by 0x420970 */
    BuildingMaskList siteMask;    /* +0x2D0: the cells that must be free */
    BuildingMaskList heightMask;  /* +0x2E0: the cells whose heights are averaged */
    BuildingMaskList mask2F0;     /* +0x2F0: meaning not known (cleared by 0x420970) */
    BuildingMaskList mask300;     /* +0x300: meaning not known (cleared by 0x420970) */
    BuildingMaskList mask310;     /* +0x310: meaning not known (water kinds) */
    BuildingMaskList mask320;     /* +0x320: meaning not known (water kinds) */
    BuildingMaskList mask330;     /* +0x330: meaning not known (walk 1 of CBuilding, set when isWaterKind is set) */
    BuildingMaskList mask340;     /* +0x340: meaning not known (water kinds) */

    /* the record of an index in the table at 0x68CFB0 (83 * race + building type, or kind + 83 * race): 0x350 bytes each */
    static BuildingFootprint &At(uint32_t index)
    {
        return reinterpret_cast<BuildingFootprint *>(::game::buildings::BuildingInfoAddress())[index];
    }

    /* 0x420680 (cdecl, no arguments; ret 0): the at-exit destructor of the 415-record table at 0x68CFB0 (registered by 0x420670).
       Once only: bit 0 of the guard byte at 0x68CFA8 is set first. The CRT iterator calls Lists4207C0::Release on each record,
       last first. */
    static void DestroyTableAtExit();

    /* the pile at index (16 bytes each, from +0x3C) */
    BuildingPileRecord &Pile(uint32_t index)
    {
        return piles[index];
    }
    const BuildingPileRecord &Pile(uint32_t index) const
    {
        return piles[index];
    }

    /* the settler at index (12 bytes each, from +0xE0) */
    BuildingSettlerRecord &Settler(uint32_t index)
    {
        return settlers[index];
    }
    const BuildingSettlerRecord &Settler(uint32_t index) const
    {
        return settlers[index];
    }

    /* the patch at index (16 bytes each, from +0x1F8) */
    BuildingPatchRecord &Patch(uint32_t index)
    {
        return patches[index];
    }

    /* the dword of the trigger job table for a slot (from +0x298); the slot is not range checked, as in the original */
    uint32_t &TriggerJob(int32_t slot)
    {
        return triggerJobs[slot];
    }

    /* the builder approach at index; the index is not range checked (more than 10 approaches write into the flag fields) */
    Approach &ApproachAt(uint32_t index)
    {
        return (approach + 0)[index];
    }
};
static_assert(offsetof(BuildingFootprint, approachCount) == 0x07, "BuildingFootprint::approachCount");
static_assert(offsetof(BuildingFootprint, approach) == 0x08, "BuildingFootprint::approach");
static_assert(offsetof(BuildingFootprint, flagPointX) == 0x26, "BuildingFootprint::flagPointX");
static_assert(offsetof(BuildingFootprint, testDx) == 0x2A, "BuildingFootprint::testDx");
static_assert(offsetof(BuildingFootprint, flagX) == 0x2C, "BuildingFootprint::flagX");
static_assert(offsetof(BuildingFootprint, flagY) == 0x30, "BuildingFootprint::flagY");
static_assert(offsetof(BuildingFootprint, minDx) == 0x34, "BuildingFootprint::minDx");
static_assert(offsetof(BuildingFootprint, tradePileCount) == 0x39, "BuildingFootprint::tradePileCount");
static_assert(offsetof(BuildingFootprint, settlerNumber) == 0xDC, "BuildingFootprint::settlerNumber");
static_assert(offsetof(BuildingFootprint, patchSettlerSlot) == 0x1DC, "BuildingFootprint::patchSettlerSlot");
static_assert(offsetof(BuildingFootprint, kind) == 0x1DD, "BuildingFootprint::kind");
static_assert(offsetof(BuildingFootprint, inhabitant) == 0x1DE, "BuildingFootprint::inhabitant");
static_assert(offsetof(BuildingFootprint, influenceRadius) == 0x1E4, "BuildingFootprint::influenceRadius");
static_assert(offsetof(BuildingFootprint, dummyValue) == 0x1F0, "BuildingFootprint::dummyValue");
static_assert(offsetof(BuildingFootprint, hitpoints) == 0x1F4, "BuildingFootprint::hitpoints");
static_assert(offsetof(BuildingFootprint, piles) == 0x03C, "BuildingFootprint::piles");
static_assert(offsetof(BuildingFootprint, settlers) == 0x0E0, "BuildingFootprint::settlers");
static_assert(offsetof(BuildingFootprint, patches) == 0x1F8, "BuildingFootprint::patches");
static_assert(offsetof(BuildingFootprint, triggerJobs) == 0x298, "BuildingFootprint::triggerJobs");
static_assert(offsetof(BuildingFootprint, byteList2C0) == 0x2C0, "BuildingFootprint::byteList2C0");
static_assert(offsetof(BuildingFootprint, siteMask) == 0x2D0, "BuildingFootprint::siteMask");
static_assert(offsetof(BuildingFootprint, heightMask) == 0x2E0, "BuildingFootprint::heightMask");
static_assert(offsetof(BuildingFootprint, mask2F0) == 0x2F0, "BuildingFootprint::mask2F0");
static_assert(offsetof(BuildingFootprint, mask310) == 0x310, "BuildingFootprint::mask310");
static_assert(offsetof(BuildingFootprint, mask340) == 0x340, "BuildingFootprint::mask340");
static_assert(sizeof(BuildingFootprint) == 0x350, "BuildingFootprint is 0x350 bytes");

} /* namespace game::buildings */

/* 0x420680 (cdecl, no arguments; ret 0): BuildingFootprint::DestroyTableAtExit */
void CC_CDECL S4R_BuildingFootprint_DestroyTableAtExit(void);

#endif
