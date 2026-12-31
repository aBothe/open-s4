/* GfxRenderEnvironment.hpp - 0x417AE0 (cdecl, three stack arguments, ret; returns al). Guessed name: UpdateRenderEnvironment. It
 * stores its first, second and third arguments and the screen position of the client origin in the render configuration, then
 * asks GfxEngine.dll to rebuild the render environment and shows the GUI surface 0. */
#ifndef S4E_GFX_GFXRENDERENVIRONMENT_HPP
#define S4E_GFX_GFXRENDERENVIRONMENT_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace gfx {

/* 0x417AE0 (cdecl, three stack arguments; ret; returns al). Returns true when the third argument is 1 or less, when the engine
 * is inhibited (0x46CE5E) and when the rebuild succeeded; false when GfxEngine.dll refuses the rebuild. */
bool CC_CDECL S4R_UpdateRenderEnvironment(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);

} // namespace gfx
} // namespace editor

#endif
