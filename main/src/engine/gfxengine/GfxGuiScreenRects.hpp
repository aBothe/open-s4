/*
 * GfxGuiScreenRects.hpp - the clipped screen rectangles of the 14 GUI surfaces (0x18C40B88). The left and top of
 * rectangle 9 (0x18C40C18) are CameraViewState::CameraBase().
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGUISCREENRECTS_HPP
#define S4R_ENGINE_GFXENGINE_GFXGUISCREENRECTS_HPP

#include "msvc6.h"

namespace engine::gfxengine {

inline RECT s_guiScreenRects[14] = {};

} /* namespace engine::gfxengine */

#endif
