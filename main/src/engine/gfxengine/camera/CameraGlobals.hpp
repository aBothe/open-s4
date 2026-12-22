/*
 * CameraGlobals.hpp - GfxEngine globals of the camera window draw (0x18C2C240), set by EnableCameraWindow (0x18C07D10).
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERA_CAMERAGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_CAMERA_CAMERAGLOBALS_HPP

#include "msvc6.h"

namespace engine::gfxengine::camera {

inline int32_t &CameraWidth() { return GAME_VAR(int32_t, 0x18C39048); }  /* the width of the camera window */
inline int32_t &CameraHeight() { return GAME_VAR(int32_t, 0x18C3904C); } /* its height */

} // namespace engine::gfxengine::camera

#endif
