/* game/CameraView.hpp - the values of the map view. triangleSize is the width of a map triangle on screen in pixels, the
   camera triangle size GfxEngine gets as 16.16 fixed point (0x66177C in the exe). */
#pragma once

namespace game {

struct CameraView {
    static inline int triangleSize = 0x18;
};

}
