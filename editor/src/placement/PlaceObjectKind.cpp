/* PlaceObjectKind.cpp - 0x4182F0 for the random-kind ground keys (see PlaceObjectKind.hpp). Checked against the listing
 * 0x418BFE to 0x418CF5, 0x418D19 to 0x418D35, 0x418E0B to 0x418F3C. The random draws keep the listing's order and count
 * (NextBelow with the bound of each arm), one draw per point. */

#include "placement/PlaceObjectKind.hpp"

#include <stdint.h>

#include "editing/EditingRandomSequence.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementSetup.hpp"
#include "placement/PlacementObjectKindTail.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kTableSevenKey = 0xEC;
constexpr int32_t kArcKey = 0xEE;
constexpr int32_t kFourKindKey = 0xF0;
constexpr int32_t kOwnerKindKey = 0xF1;
constexpr int32_t kTenKindKey = 0xF2;
constexpr int32_t kFiveKindKey = 0xF3;
constexpr int32_t kFortyOneKindKey = 0xEA;
constexpr int32_t kTwentyKindKey = 0xEB;
constexpr int32_t kSevenKindKey = 0xEF;
constexpr int32_t kTwentySixKindKey = 0xED;

/* the kinds of 0xEC for NextBelow(10) = 0..9 (listing 0x418E21 to 0x418E53, dword table 0x41AF34) */
constexpr int32_t kTenKindValues[10] = {0x32, 0x32, 0x78, 0x78, 0x79, 0x79, 0x7A, 0x7A, 0x34, 0x35};

/* the kinds of 0xF0 for NextBelow(4) = 0..3 */
constexpr int32_t kFourKindValues[4] = {0x5D, 0x63, 0x64, 0x65};

/* the kinds of 0xF1 for NextBelow(4) = 0..3 */
constexpr int32_t kOwnerKindValues[4] = {0x6B, 0x6C, 0x6D, 0x6E};

/* the kinds of 0xEA for NextBelow(41) = 0..40 (switch B, 0x418960: byte table 0x41AE60, dword table 0x41AE20; 40 is the
 * default 0x418967.. 0x4189D7 of the listing: 0x50) */
constexpr int32_t kFortyOneKindValues[40] = {
    0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x03, 0x03, 0x03, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05,
    0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x08, 0x08, 0x08, 0x09, 0x09, 0x09, 0x0A, 0x0A, 0x0A,
    0x0F, 0x0F, 0x0F, 0x10, 0x10, 0x10, 0x4C, 0x4D, 0x4E, 0x4F};
constexpr int32_t kFortyOneKindDefault = 0x50;

/* 0xEB: 0x38 + the draw of NextBelow(20) for 0..18 (switch C, 0x4189F0: dword table 0x41AE88); 19 is the default 0x4B */
constexpr int32_t kTwentyKindFirst = 0x38;
constexpr int32_t kTwentyKindDefault = 0x4B;
constexpr int32_t kTwentyKindLastIndex = 18;

/* 0xEF: 0x2B + the draw of NextBelow(7) (switch D, 0x418AAB: dword table 0x41AED4) */
constexpr int32_t kSevenKindFirst = 0x2B;

/* 0xED: 0x7C + the draw of NextBelow(26) for 0..12 (switch I, 0x418D3A: dword table 0x41AF00, entry k is 0x7C + k). The
 * draws 13..25 take the default branch 0x418DD4, which stores nothing: the kind is then the stack slot [esp + 0x18] of
 * 0x4182F0 as the earlier code of the call left it (listing 0x418DF2). No code of the function writes that slot except the
 * 13 entries of the table, and the slot is not a result of this call. The port keeps the kind of the last store (0 before
 * the first one); the real leftover is stack memory of earlier calls, which is not reproduced. */
constexpr int32_t kTwentySixKindFirst = 0x7C;
constexpr int32_t kTwentySixKindLastIndex = 12;
int32_t lastStoredTwentySixKind = 0;

/* 0xEE: 0xA6 + the draw of NextBelow(3); 0xF2: 0x4C + the draw of NextBelow(10); 0xF3: 0xB8 + the draw of NextBelow(5) when it
 * is 0..3, and 0xBC for 4 (listing 0x418C0D, the default of the compare chain) */
constexpr int32_t kArcKindFirst = 0xA6;
constexpr int32_t kTenKindFirst = 0x4C;
constexpr int32_t kFiveKindFirst = 0xB8;
constexpr int32_t kFiveKindDefault = 0xBC;

/* the random draw of the arm (NextBelow with bound) */
int32_t Draw(uint32_t bound) {
    return static_cast<int32_t>(editing::RandomSequence::NextBelow(bound));
}

/* the kind of the key, drawn at this point (the draws happen in the order of the listing) */
int32_t KindOfKey(int32_t toolKey) {
    switch (toolKey) {
    case kTableSevenKey:
        return kTenKindValues[Draw(10)];
    case kArcKey:
        return kArcKindFirst + Draw(3);
    case kFourKindKey:
        return kFourKindValues[Draw(4)];
    case kOwnerKindKey:
        return kOwnerKindValues[Draw(4)];
    case kTenKindKey:
        return kTenKindFirst + Draw(10);
    case kFiveKindKey: {
        const int32_t draw = Draw(5);
        return draw <= 3 ? kFiveKindFirst + draw : kFiveKindDefault;
    }
    case kFortyOneKindKey: {
        const int32_t draw = Draw(41);
        return draw < 40 ? kFortyOneKindValues[draw] : kFortyOneKindDefault;
    }
    case kTwentyKindKey: {
        const int32_t draw = Draw(20);
        return draw <= kTwentyKindLastIndex ? kTwentyKindFirst + draw : kTwentyKindDefault;
    }
    case kSevenKindKey:
        return kSevenKindFirst + Draw(7);
    case kTwentySixKindKey: {
        const int32_t draw = Draw(26);
        if (draw <= kTwentySixKindLastIndex) {
            lastStoredTwentySixKind = kTwentySixKindFirst + draw;
        }
        return lastStoredTwentySixKind;
    }
    default:
        return 0;
    }
}

/* the key path of the pair loop for the listed keys */
void ObjectKindKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY) {
    (void)cell;
    const int32_t kind = KindOfKey(frame.toolKey);
    RemoveOrAddObjectOfKind(frame, kind, pointX, pointY);
}

bool IsKindKey(int32_t toolKey) {
    return toolKey == kTableSevenKey || toolKey == kArcKey || toolKey == kFourKindKey || toolKey == kOwnerKindKey ||
           toolKey == kTenKindKey || toolKey == kFiveKindKey || toolKey == kFortyOneKindKey || toolKey == kTwentyKindKey ||
           toolKey == kSevenKindKey || toolKey == kTwentySixKindKey;
}

} // namespace

/* 0x4182F0 for the keys listed in the header */
int32_t CC_CDECL PlaceObjectKind(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsKindKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, ObjectKindKey);
    return -1;
}

} // namespace placement
} // namespace editor
