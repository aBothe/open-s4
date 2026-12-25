/*
 * CameraGlobals.hpp - GfxEngine globals of the camera window draw (0x18C2C240), set by EnableCameraWindow (0x18C07D10).
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERA_CAMERAGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_CAMERA_CAMERAGLOBALS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine::camera {

inline int32_t &CameraWidth() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x58)); }  /* the width of the camera window */
inline int32_t &CameraHeight() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x5C)); } /* its height */
/* the second dword of CameraViewState::CameraWindow() (origin.y), read unsigned by the grid mode (GUESS: the name is from
 * the column code, which multiplies the flags by it) */
inline uint32_t &CameraGridScale() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x54)); }

/* the camera view of the last frame (saved by CameraDraw::SetupView after its self-blit; the Previous* names are GUESSES
 * from that use). The values are the camera's own, not the landscape's (landscape::Previous* and Saved* are other dwords) */
inline int32_t &CameraPreviousScrollX() { return GAME_VAR(int32_t, GFX_ADDR(S4R_previousScroll)); }
inline int32_t &CameraPreviousScrollY() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_cameraState) + 0x8)); }
inline int32_t &CameraPreviousFracX() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0x4)); }
inline int32_t &CameraPreviousFracY() { return GAME_VAR(int32_t, GFX_ADDR(S4R_scrollState)); }
/* the origin of the last full redraw (set when the view changed; the dirty tests of the next frames compare against it) */
inline int32_t &CameraRedrawScrollX() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0x1C)); }
inline int32_t &CameraRedrawScrollY() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_landscapeState) + 0x8)); }
inline int32_t &CameraRedrawFracX() { return GAME_VAR(int32_t, GFX_ADDR(S4R_previousFraction)); }
inline int32_t &CameraRedrawFracY() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_scrollState) + 0xC)); }
/* the running sums of the scroll deltas that the dirty tests correct (GUESS: names from their use) */
inline int32_t &CameraDeltaSumX() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_cameraState) + 0x4)); }
inline int32_t &CameraDeltaSumY() { return GAME_VAR(int32_t, GFX_ADDR(S4R_cameraState)); }

} // namespace engine::gfxengine::camera

#endif
