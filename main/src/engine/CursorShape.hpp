/* engine/CursorShape.hpp - CursorShape: the index of a mouse pointer of GfxEngine (IGfxEngine::SetCursorShape; 36 pointers, the
   resources of GfxResources::kCursorIds). Only the ones the game code asks for are listed; the names follow their pictures. */
#ifndef S4R_ENGINE_CURSORSHAPE_HPP
#define S4R_ENGINE_CURSORSHAPE_HPP

#include <stdint.h>

namespace engine {

enum class CursorShape : int32_t {
    Arrow            = 0x00,
    PlaceBuilding    = 0x03,
    Hourglass        = 0x04,
    TradeDestination = 0x06,
    Waypoint         = 0x07,   /* Shift with soldiers */
    WorkingArea      = 0x09,
    Walk             = 0x0A,   /* Alt with settlers */
    Gardener         = 0x0B,
    Geologist        = 0x0D,
    Priest           = 0x0F,
    Sword            = 0x11,   /* soldiers, war machines and ships */
    Patrol           = 0x13,   /* Ctrl with soldiers, and MoveWithModifier8 */
    Pioneer          = 0x15,
    Saboteur         = 0x18,
    Thief            = 0x1B,
    Sleep            = 0x1F,   /* CStateGame_View */
    Cart             = 0x20,
    CameraTarget     = 0x22,
};

}

#endif
