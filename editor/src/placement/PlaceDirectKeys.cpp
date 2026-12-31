/* PlaceDirectKeys.cpp - 0x4182F0 for the keys 0xD7 and 0xF6 (see PlaceDirectKeys.hpp). Checked against the listing at
 * 0x418796 to 0x418817 (0xF6 at 0x41879E, 0xD7 at 0x418807). Both paths leave through the plain epilogue (0x41AD80: -1),
 * not through the shared tail. */

#include "placement/PlaceDirectKeys.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "placement/PlacementFrame.hpp"
#include "placement/PlacementSetup.hpp"
#include "views/MapMarks.hpp"

namespace editor {
namespace placement {

namespace {

constexpr int32_t kClearLineKey = 0xD7;
constexpr int32_t kPartyStartKey = 0xF6;

/* the margin of the party start from each edge of the map, in cells (0x41879E: cmp with 0xA, and W - 0xA) */
constexpr int32_t kPartyStartMargin = 10;

/* 0x46C8D4: the chosen player; its slot takes the party start (the name is a guess, see the other files that read it) */
inline int32_t &ChosenPlayer() { return OriginalGlobal<int32_t>(0x46C8D4); }

/* 0x41879E to 0x4187B7: the position is inside the margin on both axes */
bool InsidePartyStartMargin(int32_t mapX, int32_t mapY) {
    const int32_t limit = mapsupport::MapWidth() - kPartyStartMargin;
    return mapX >= kPartyStartMargin && mapX < limit && mapY >= kPartyStartMargin && mapY < limit;
}

} // namespace

/* 0x4182F0 for the keys 0xD7 and 0xF6 (see PlaceDirectKeys.hpp) */
int32_t CC_CDECL PlaceDirectKeys(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (toolKey != kClearLineKey && toolKey != kPartyStartKey) {
        return 0;
    }
    BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag, leftButtonFlag, shiftFlag);

    if (toolKey == kClearLineKey) {
        /* 0x418807: the cdecl call takes the map position as x and y (pushes of edi, then ebp) */
        views::S4R_ClearLineToNearestMarkedCell(mapX, mapY);
        return -1;
    }

    /* 0x41879E to 0x4187FE: the party start, inside the margin only */
    if (!InsidePartyStartMargin(mapX, mapY)) {
        return -1;
    }
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    setup.SetSlotSecondValue(ChosenPlayer(), static_cast<uint32_t>(mapX));
    setup.SetSlotThirdValue(ChosenPlayer(), static_cast<uint32_t>(mapY));
    mapsupport::RandomMapSetup::StampSlotsIntoMinimap();
    return -1;
}

} // namespace placement
} // namespace editor
