/* SelectionMode.hpp - game::SelectionMode, the dword at CInputProcessor +0x50 (0x794BE8): what the next click on the map does.
 * CLogic::UpdateCursor (0x4B2A20) picks the cursor from it. The names come from the handler that writes each value and the
 * handler the input state machine (BuildEventList) then runs for the left click (event 0x1DD). The values are not the state
 * numbers of that machine: its state 8 (magic spell) writes no mode. 2 and 8 are never written. */
#ifndef S4R_GAME_SELECTIONMODE_HPP
#define S4R_GAME_SELECTIONMODE_HPP

#include <stdint.h>

namespace game {

enum class SelectionMode : int32_t {
    None                  = 0,  /* ResetSelectionDisplay (0x4AF420) */
    Selection             = 1,  /* written only by PickTileObjects (0x4B0770), after the pick; a guess: ordinary selecting does not write it */
    WorkingArea           = 3,  /* ShowWorkingArea; the click runs SendWorkingArea; cursor 9 */
    PlaceBuilding         = 4,  /* EnterBuildingPlacement; the click runs SendPlaceBuilding */
    PlaceBuildingScan     = 5,  /* UpdateSiteScan (0x4AF680) after its first step */
    PlaceBuildingRescan   = 6,  /* UpdateSiteScan after a successful step: the further steps run every sixth call */
    TradeDestination      = 7,  /* slot 84 (0x4AC1A0); the click runs SendTradeDestination */
    MoveWithModifier8     = 9,  /* slot 148 (0x4AE1D0); the click sends a move order with flags 8; cursor 0x13. A guess: what
                                   flag 8 of a move does is not known */
    PickCameraTarget      = 10, /* slot 332 (0x4B0760); the click runs PickTileObjects, which stores the object in 0xA18262,
                                   the object the camera window (0x4E4BD0, 0x55F2E0) follows; cursor 0x22 */
};

} // namespace game

#endif
