/* VictoryConditionRecord.hpp - the 0x53 bytes of victory conditions that the property sheet of 0x42AFF0 edits. The
 * dialogs work on the record at 0x4A4750; "apply" copies it to 0x4906F8 (0x42D120). Names are guesses, taken from the
 * captions of the dialogs. */
#ifndef S4E_EDITING_VICTORYCONDITIONRECORD_HPP
#define S4E_EDITING_VICTORYCONDITIONRECORD_HPP

#include <stddef.h>
#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace editing {

#pragma pack(push, 1)
struct VictoryConditionRecord {
    static constexpr int32_t kPartyCount = 8;
    static constexpr int32_t kBuildingCount = 10;
    static constexpr int32_t kAreaCount = 5;
    static constexpr int32_t kGoodsCount = 3;

    struct Building {
        int8_t party;        /* 0 based; -1 is none (8 while the dialog edits it) */
        int8_t buildingType; /* 1 based */
    };
    struct Area {
        uint8_t enabled;
        uint16_t x;
        uint16_t y;
    };
    struct Goods {
        uint16_t amount;
        int8_t good; /* 1 based */
    };

    uint8_t destroyPartiesEnabled;      /* +0x00 */
    uint8_t destroyParties[kPartyCount]; /* +0x01: the parties 2 to 9 of the script */
    uint8_t destroyBuildingsEnabled;    /* +0x09 */
    Building buildings[kBuildingCount]; /* +0x0A */
    uint8_t areasEnabled;               /* +0x1E */
    Area areas[kAreaCount];             /* +0x1F */
    uint8_t timeEnabled;                /* +0x38 */
    uint16_t minutes[kPartyCount];      /* +0x39 */
    uint8_t goodsEnabled;               /* +0x49 */
    Goods goods[kGoodsCount];           /* +0x4A */
};
#pragma pack(pop)

static_assert(offsetof(VictoryConditionRecord, areasEnabled) == 0x1E, "VictoryConditionRecord::areasEnabled");
static_assert(offsetof(VictoryConditionRecord, timeEnabled) == 0x38, "VictoryConditionRecord::timeEnabled");
static_assert(offsetof(VictoryConditionRecord, goodsEnabled) == 0x49, "VictoryConditionRecord::goodsEnabled");
static_assert(sizeof(VictoryConditionRecord) == 0x53, "VictoryConditionRecord size");

/* the record the dialogs edit */
inline VictoryConditionRecord &WorkingVictoryConditions() { return OriginalGlobal<VictoryConditionRecord>(0x4A4750); }
/* the record as last applied */
inline VictoryConditionRecord &AppliedVictoryConditions() { return OriginalGlobal<VictoryConditionRecord>(0x4906F8); }
/* set by every page of the sheet on "apply" */
inline int32_t &VictoryConditionsAccepted() { return OriginalGlobal<int32_t>(0x4A87A4); }

} // namespace editing
} // namespace editor

#endif
