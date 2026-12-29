/* game/objects/DrawRecord.hpp - the draw record at 0x732C98 that every StepAndDraw (virtual slot 5 of the map objects and of
   the building roles) fills: the image words that the graphics manager writes, then what the object adds to them. The map
   object's StepAndDraw returns its address. No RTTI: the name and the field names are guesses from the writers; the parts
   that no rebuilt code names are padding. */
#ifndef S4R_DRAWRECORD_HPP
#define S4R_DRAWRECORD_HPP

#include "CInputProcessor.hpp"
#include "game/objects/SelectionMark.hpp"
#include "msvc6.h"
#include "game/objects/ObjectFlags.hpp"

namespace game::simulation {
class CBuilding;
}
void CC_THISCALL S4R_CBuilding_RecordOnScreenValue(game::simulation::CBuilding *self);

namespace game {
namespace simulation {

struct DrawRecord {
    /* one extra image over a building: the image (two dwords of the graphics manager) and its place */
    struct LevelImage {
        uint32_t image[2];
        int32_t  x;
        int32_t  y;
    };

    /* the image of an object that a building shows (0x4544B0 writes it) */
    struct TargetImage {
        uint32_t words[4];
    };

    /* the image of one pile (CPile::WriteImageRecord, 0x41A2A0, writes it) */
    struct PileImage {
        int32_t words[4];
    };

    static inline const uintptr_t kAddress = 0x00732C98u;
    static DrawRecord &Instance() { return *reinterpret_cast<DrawRecord *>(kAddress); }

    /* the byte at 0x794C02: the first of the two pick flags (the name A is a guess from the two addresses) */
    static uint8_t &PickFlagA() { return GAME_VAR(uint8_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x6A))); }
    /* the byte at 0x794BCC: the second pick flag (the name B is a guess) */
    static uint8_t &PickFlagB() { return GAME_VAR(uint8_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x34))); }

    /* the screen-value recording (0x470E50, RecordOnScreenValue) of the object, run before its draw when either of the two
       pick flags is set */
    static void RecordPickIfRequested(void *object)
    {
        if (PickFlagA() != 0 || PickFlagB() != 0)
            S4R_CBuilding_RecordOnScreenValue(static_cast<game::simulation::CBuilding *>(object));
    }

    /* visible: the object's flags have Visible and not Hidden */
    void SetVisibility(ObjectFlags flags)
    {
        visible = (flags & (ObjectFlags::Visible | ObjectFlags::Hidden)) == ObjectFlags::Visible ? 1 : 0;
    }

    void SetKindAndVisibility(uint8_t objectKind, ObjectFlags flags)
    {
        kind = objectKind;
        SetVisibility(flags);
    }

    uint32_t    word20Backup;            /* +0x00: the castle puts word20 back here after the military step */
    char        pad04[0x0C - 0x04];
    uint32_t    word0C;            /* +0x0C: cleared by the vehicles' sprite step */
    char        pad10[0x14 - 0x10];
    uint8_t     frame;             /* +0x14: the health frame of ships and catapults */
    uint8_t     level;             /* +0x15: the level of war ships and catapults */
    SelectionMark selectionMark;       /* +0x16: the mark drawn over a selected object */
    char        pad17;
    int32_t     flagX;             /* +0x18: from the building type record +0x2C (military) */
    int32_t     flagY;             /* +0x1C: from the building type record +0x30 (military) */
    uint32_t    word20;            /* +0x20 */
    char        pad24[0x48 - 0x24];
    uint32_t    ownerImage[2];     /* +0x48: the player's image (graphics manager slot 1; military) */
    uint32_t    raceImage[2];      /* +0x50: the image by race (0x5864E0; military) */
    uint32_t    word58;            /* +0x58: cleared by the building */
    uint32_t    progress;          /* +0x5C: 0xFFFF down to 0 (the building site), 0xFFFE minus a product (vehicles) */
    char        pad60[0x68 - 0x60];
    LevelImage  levels[6];         /* +0x68: [0] is the level image of a role; the military building uses more */
    TargetImage targets[21];       /* +0xC8 */
    PileImage   piles[11];         /* +0x218 */
    uint8_t     kind;              /* +0x2C8: the kind byte of the drawn object */
    char        pad2C9;
    uint8_t     visible;           /* +0x2CA */
    uint8_t     ownerColour;       /* +0x2CB: the colour of the owner player */
    uint8_t     stepRemaining;     /* +0x2CC: of a moving object */
    uint8_t     direction;         /* +0x2CD: the object's byte +0x44 */
};

static_assert(offsetof(DrawRecord, word0C) == 0x0C, "word0C");
static_assert(offsetof(DrawRecord, frame) == 0x14, "frame");
static_assert(offsetof(DrawRecord, selectionMark) == 0x16, "selectionMark");
static_assert(offsetof(DrawRecord, flagX) == 0x18, "flagX");
static_assert(offsetof(DrawRecord, word20) == 0x20, "word20");
static_assert(offsetof(DrawRecord, ownerImage) == 0x48, "ownerImage");
static_assert(offsetof(DrawRecord, raceImage) == 0x50, "raceImage");
static_assert(offsetof(DrawRecord, progress) == 0x5C, "progress");
static_assert(offsetof(DrawRecord, levels) == 0x68, "levels");
static_assert(offsetof(DrawRecord, targets) == 0xC8, "targets");
static_assert(offsetof(DrawRecord, piles) == 0x218, "piles");
static_assert(offsetof(DrawRecord, kind) == 0x2C8, "kind");
static_assert(offsetof(DrawRecord, ownerColour) == 0x2CB, "ownerColour");
static_assert(offsetof(DrawRecord, direction) == 0x2CD, "direction");

}
}

#endif
