/* game/roles/KindEntry.hpp - KindEntry: one record of the kind table at 0x6E2E68 (0x24 bytes; the index is race * 47 + kind; 235
   records, 0x210C bytes). Written by the building info loader 0x420B50 (BuildingTrigger.xml part, LoadBuildingInfoXml.cpp) and read by
   0x42A3C0 (ApplyKind, IBuildingRole.cpp). The field names follow the XML names of the loader. */
#ifndef S4R_GAME_ROLES_KINDENTRY_HPP
#define S4R_GAME_ROLES_KINDENTRY_HPP

#include "game/buildings/BuildingInfoMemory.hpp"
#include <stdint.h>
#include <stddef.h>

namespace game {
namespace roles {

struct KindEntry {
    int32_t  count;          /* +0x00: the slot8 value of the patch's def; signed: above zero the record gives one sound entry, else the kind's case table */
    uint8_t  index;          /* +0x04: the sound slot of the entry (and of the job counter) (the patch's slot) */
    uint8_t  kindType;       /* +0x05: ValueByName of the patch's type */
    uint8_t  param;          /* +0x06: the limit of the entry (zero: the graphics job count) (the patch's duration) */
    uint8_t  pad07;
    uint32_t soundId;        /* +0x08: the sound's def (slot8, -1 becomes 0) */
    uint8_t  chance;         /* +0x0C: the sound's random (zero becomes 100) */
    uint8_t  trigger;        /* +0x0D: the effect's sound frame */
    uint8_t  pad0E[2];
    int32_t  level;          /* +0x10: slot8 of the effect's def; signed: above zero the level part is set */
    uint16_t effectX;        /* +0x14: the effect's x; the word of the role at +0x168 */
    uint16_t effectY;        /* +0x16: the effect's y; the word of the role at +0x16A */
    uint8_t  levelLimit;     /* +0x18: the effect's duration */
    uint8_t  levelFlags;     /* +0x19: the effect's smoke */
    uint8_t  pad1A[2];
    uint32_t extraSoundId;   /* +0x1C: the effect's sound def (slot8, -1 becomes 0) */
    uint8_t  extraChance;    /* +0x20: the effect's sound random */
    uint8_t  extraTrigger;   /* +0x21: not written by the loader */
    uint8_t  pad22[2];

    /* the record at index race * 47 + kind of the kind table; the table is zeroed by the loader before its trigger part */
    static KindEntry &At(uint32_t index)
    {
        return reinterpret_cast<KindEntry *>((::game::buildings::BuildingInfoAddress() + 0x55EB8u))[index];
    }
};
static_assert(sizeof(KindEntry) == 0x24, "KindEntry is 0x24 bytes");
static_assert(offsetof(KindEntry, soundId) == 0x08, "KindEntry::soundId");
static_assert(offsetof(KindEntry, level) == 0x10, "KindEntry::level");

} /* namespace roles */
} /* namespace game */

#endif
