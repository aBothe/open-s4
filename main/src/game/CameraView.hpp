/* game/CameraView.hpp - the values of the map view. triangleSize is the width of a map triangle on screen in pixels, the
   camera triangle size GfxEngine gets as 16.16 fixed point (0x66177C in the exe). */
#ifndef S4R_GAME_CAMERAVIEW_HPP
#define S4R_GAME_CAMERAVIEW_HPP

namespace game {

struct CameraView {
    static inline int triangleSize = 0x18;
};

}

#endif
