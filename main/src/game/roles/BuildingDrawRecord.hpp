/* game/roles/BuildingDrawRecord.hpp - the draw record that a building role's StepAndDraw (virtual slot 5) fills. CBuilding::
   StepAndDraw passes the block at 0x732C98. No RTTI: the name and the field names are guesses from the writers. Parts that no
   rebuilt code names are left as padding (the graphics manager writes the first words). */
#ifndef S4R_BUILDINGDRAWRECORD_HPP
#define S4R_BUILDINGDRAWRECORD_HPP

#include "msvc6.h"

namespace game {
namespace roles {

struct BuildingDrawRecord {
    /* one extra image over the building: the image (two dwords of the graphics manager) and its place */
    struct LevelImage {
        uint32_t image[2];
        int32_t  x;
        int32_t  y;
    };

    /* the image of an object that the building shows (0x4544B0 writes it) */
    struct TargetImage {
        uint32_t words[4];
    };

    /* the image of one pile (CPile::WriteImageRecord, 0x41A2A0, writes it) */
    struct PileImage {
        int32_t words[4];
    };

    uint32_t    word00;            /* +0x00: the castle puts word20 back here after the military step */
    char        pad04[0x18 - 0x04];
    int32_t     flagX;             /* +0x18: from the building type record +0x2C (military) */
    int32_t     flagY;             /* +0x1C: from the building type record +0x30 (military) */
    uint32_t    word20;            /* +0x20 */
    char        pad24[0x48 - 0x24];
    uint32_t    ownerImage[2];     /* +0x48: the player's image (graphics manager slot 1; military) */
    uint32_t    raceImage[2];      /* +0x50: the image by race (0x5864E0; military) */
    char        pad58[0x5C - 0x58];
    uint32_t    buildProgress;     /* +0x5C: 0xFFFF down to 0 (the building site) */
    char        pad60[0x68 - 0x60];
    LevelImage  levels[6];         /* +0x68: [0] is the level image of the role; the military building uses more */
    TargetImage targets[21];       /* +0xC8 */
    PileImage   piles[11];         /* +0x218 */
    char        pad2C8[0x2CB - 0x2C8];
    uint8_t     ownerColour;       /* +0x2CB: the colour of the owner player */
};

static_assert(offsetof(BuildingDrawRecord, flagX) == 0x18, "flagX");
static_assert(offsetof(BuildingDrawRecord, word20) == 0x20, "word20");
static_assert(offsetof(BuildingDrawRecord, ownerImage) == 0x48, "ownerImage");
static_assert(offsetof(BuildingDrawRecord, raceImage) == 0x50, "raceImage");
static_assert(offsetof(BuildingDrawRecord, buildProgress) == 0x5C, "buildProgress");
static_assert(offsetof(BuildingDrawRecord, levels) == 0x68, "levels");
static_assert(offsetof(BuildingDrawRecord, targets) == 0xC8, "targets");
static_assert(offsetof(BuildingDrawRecord, piles) == 0x218, "piles");
static_assert(offsetof(BuildingDrawRecord, ownerColour) == 0x2CB, "ownerColour");

}
}

#endif
