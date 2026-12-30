/* game/ai/CAIPlayerSettings.hpp - CAIPlayerSettings: one row of a player slot of CAIPlayerSlotTable (the record the slot's
   `current` points at). A member is one column; the names are those of the config objects that fill the columns
   (CAIPlayerSlotTable::ColumnObject). Namespace game::ai. */
#ifndef S4R_CAIPLAYERSETTINGS_HPP
#define S4R_CAIPLAYERSETTINGS_HPP

#include <stddef.h>
#include <stdint.h>

namespace game::ai {

struct CAIPlayerSettings {
    int32_t attackMode;                 /* +0x00: the attack does nothing below 1 */
    int32_t attackDelay;                /* +0x04: the attack waits until the tick is above this times 840 */
    int32_t attackChancePartial;        /* +0x08 */
    int32_t attackThresholdPartial;     /* +0x0C */
    int32_t attackThresholdTotal;       /* +0x10 */
    int32_t soldierLimitAbsolute;       /* +0x14 */
    int32_t soldierLimitRelative;       /* +0x18 */
    int32_t warmachineMode;             /* +0x1C */
    int32_t magicMode;                  /* +0x20 */
    int32_t spellMask;                  /* +0x24 */
    int32_t spellFlags;                 /* +0x28 */
    int32_t darkTribeManaPerSphere;                 /* +0x2C */
    int32_t darkTribeMaxFarmsBase;                  /* +0x30 */
    int32_t darkTribeMaxFarmsPerHour;               /* +0x34 */
    int32_t darkTribeExtraManaBaseAmount;           /* +0x38 */
    int32_t darkTribeExtraManaAmountPerFarm;        /* +0x3C */
    int32_t darkTribeExtraManaDelay;                /* +0x40 */
    int32_t darkTribeExtraManaLimit;                /* +0x44 */
    int32_t usePioneers;                            /* +0x48 */
    int32_t darkTribeManakopterHallDelay;           /* +0x4C */
    int32_t darkTribeManakopterDelay;               /* +0x50 */
    int32_t darkTribeManakopterLimit;               /* +0x54 */
    int32_t darkTribeAttackCheckDelay;              /* +0x58 */
};

static_assert(offsetof(CAIPlayerSettings, soldierLimitAbsolute) == 0x14, "CAIPlayerSettings layout");
static_assert(offsetof(CAIPlayerSettings, magicMode) == 0x20, "CAIPlayerSettings layout");
static_assert(offsetof(CAIPlayerSettings, darkTribeMaxFarmsBase) == 0x30, "CAIPlayerSettings layout");
static_assert(offsetof(CAIPlayerSettings, usePioneers) == 0x48, "CAIPlayerSettings layout");
static_assert(sizeof(CAIPlayerSettings) == 0x5C, "CAIPlayerSettings layout");

}

#endif
