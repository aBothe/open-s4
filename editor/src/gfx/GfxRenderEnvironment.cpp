/* GfxRenderEnvironment.cpp - 0x417AE0 (cdecl, three stack arguments, ret; returns al). Guessed name: UpdateRenderEnvironment.
 * Listing (build\editor\listing\00417ae0.asm), block by block:
 *   third argument <= 1 (signed): return true, nothing else is written;
 *   store the second and third arguments in 0x475128 and 0x485230;
 *   ClientToScreen(0x46CDAC, &point) with point = (0, 0): the origin of the client area on the screen;
 *   store the arguments and the origin in the ten dwords of 0x456F00 (see GfxRenderConfiguration);
 *   0x46CE5E set: return true;
 *   otherwise copy the ten dwords and call IGfxEngine::RebuildRenderEnvironment(engine, configuration) (stdcall, the engine
 *   object as the first stack argument): when it returns false, return false; else
 *   IGfxEngine::SetVisibilityOfGuiSurface(engine, 0, true) and return true.
 * The decompiled hint (build\editor\decompiled\00417ae0.c) calls SetVisibilityOfGuiSurface with false; the listing pushes 1 and
 * then 0 before the engine, so the call is (engine, surface 0, visible true). The listing decides. */
#include "gfx/GfxRenderEnvironment.hpp"

#include <windows.h>

#include "gfx/GfxRenderGlobals.hpp"

namespace editor {
namespace gfx {

bool CC_CDECL S4R_UpdateRenderEnvironment(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument) {
    /* cmp eax, 1 / jle: a third argument of one or less changes nothing */
    if (thirdArgument <= 1) {
        return true;
    }

    LastThirdArgument() = thirdArgument;
    LastSecondArgument() = secondArgument;

    POINT origin;
    origin.x = 0;
    origin.y = 0;
    ClientToScreen(static_cast<HWND>(RenderWindowHandle()), &origin);

    GfxRenderConfiguration &configuration = RenderConfiguration();
    configuration.firstArgument = firstArgument;
    configuration.secondArgument = secondArgument;
    configuration.thirdArgument = thirdArgument;
    configuration.screenOriginX = static_cast<int32_t>(origin.x);
    configuration.screenOriginY = static_cast<int32_t>(origin.y);

    /* test al, al / jne: the engine is inhibited, nothing is rebuilt */
    if (GfxInhibited() != 0) {
        return true;
    }

    /* the original copies the ten dwords to the stack and passes them after the engine object */
    if (!RebuildRenderEnvironment()(GfxEngineObject(), configuration)) {
        return false;
    }
    SetVisibilityOfGuiSurface()(GfxEngineObject(), 0, true);
    return true;
}

} // namespace gfx
} // namespace editor
