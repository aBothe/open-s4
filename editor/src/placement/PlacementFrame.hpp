/* PlacementFrame.hpp - the values of one stroke of 0x4182F0 (the placement of the selected tool) that the setup, the pair
 * loop, the key paths and the shared tail pass between them. The members name the listing's stack slot (listing offset;
 * the body esp is the esp after the prologue, the entry esp minus 0x164) where the original keeps the value. Arguments are
 * copied from the caller's nine stack arguments (listing 0x168..0x188) and read only. */
#pragma once

#include <stdint.h>

namespace editor {
namespace placement {

struct PlacementFrame {
    int32_t mapX = 0;                  /* argument one, 0x168: x of the stroke point */
    int32_t mapY = 0;                  /* argument two, 0x16C: y of the stroke point */
    int32_t toolKey = 0;               /* argument three, 0x170: the tool key; the dispatch compares it */
    int32_t stateDword = 0;            /* argument five, 0x178: a spray or walk flag; zero uses the Smooth call in the tail,
                                        * nonzero SettleHeights, and a zero pair ends the pair loop */
    int32_t controlFlag = 0;           /* argument seven, 0x180: control key; nonzero clears or removes in the key paths */
    int32_t shiftFlag = 0;             /* argument nine, 0x188: shift key; nonzero clears or removes in the key paths */

    int32_t drawTrace = 0;             /* byte slot 0x54 (0 or 1): the stroke draws a trace on a move; blocks the random walk */
    uint8_t *pairPointer = nullptr;    /* esi of the pair loop, slot 0x68: the next (dx, dy) byte pair of the stroke */
    uint8_t pairX = 0;                 /* byte slot 0x13: dx of the current pair (the walk may change it) */
    uint8_t pairY = 0;                 /* byte slot 0x12: dy of the current pair */

    int32_t releaseFlag = 0;           /* slot 0x20: zero for the keys of this file; nonzero releases the undo buffer in the tail */
    int32_t noRoomCount = 0;           /* slot 0x34: out argument of SettleHeights only. The original also writes the pair x and
                                        * the key index here, which no read of this file needs (the index is passed directly) */
    int32_t cellChangedMarker = 0;     /* slot 0x3C: zero for the keys of this file; the tail tests it */
    int32_t markBufferClearPending = 0; /* slot 0x58: zero for the keys of this file; the tail tests it */
    int32_t tooSteepOneSide = 0;       /* slot 0x60: out argument of Spread and SettleHeights; zeroed in the tail */
    int32_t tooSteepBothSides = 0;     /* slot 0x64: out argument of SettleHeights */
};

} // namespace placement
} // namespace editor
