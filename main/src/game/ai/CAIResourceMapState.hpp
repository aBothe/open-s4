/* game/ai/CAIResourceMapState.hpp - the variables of CAIResourceMap (0x7DA8D8 to 0x805EC4 in the original), one block. The
 * meaning of the members is described in CAIResourceMap.hpp. */
#ifndef S4R_GAME_AI_CAIRESOURCEMAPSTATE_HPP
#define S4R_GAME_AI_CAIRESOURCEMAPSTATE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ai {

struct CAIResourceMapState {
    uint8_t  rowFlags[0x40];
    uint16_t clearedWord;
    uint8_t  unknown42[2];
    int32_t  widthCopy;
    uint8_t  unknown48[8];
    union {
        uint8_t  blockRecords[0x2B500]; /* 0xAD40 dwords Init clears */
        struct {
            uint8_t rowAboveSectors[64 * 0x2A];
            uint8_t sectorRecords[0x2B500 - 64 * 0x2A]; /* the MapSector table, one row in */
        };
    };
    uint8_t  unknown2B550[0x14];
    int32_t  blockCount;
    uint8_t  unknown2B568[0x10];
    uint8_t  timer[0x18];              /* a util::ProfileTimer the initialiser starts */
    uint8_t  unknown2B590[0xC];
    uint32_t bucketLimits[16];
    int32_t  cachedCount;
    int32_t  cursorY;
    int32_t  cursorX;
    uint32_t readyFlag;
};

static_assert(sizeof(CAIResourceMapState) == 0x2B5EC, "CAIResourceMapState size");
static_assert(offsetof(CAIResourceMapState, blockRecords) == 0x50, "blockRecords");
static_assert(offsetof(CAIResourceMapState, sectorRecords) == 0x50 + 0xA80, "sectorRecords");
static_assert(offsetof(CAIResourceMapState, blockCount) == 0x2B564, "blockCount");
static_assert(offsetof(CAIResourceMapState, timer) == 0x2B578, "timer");
static_assert(offsetof(CAIResourceMapState, bucketLimits) == 0x2B59C, "bucketLimits");
static_assert(offsetof(CAIResourceMapState, readyFlag) == 0x2B5E8, "readyFlag");

}

#endif
