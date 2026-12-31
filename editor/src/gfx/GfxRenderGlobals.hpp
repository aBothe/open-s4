/* GfxRenderGlobals.hpp - the globals and the GfxEngine.dll imports that 0x417AE0 (UpdateRenderEnvironment) uses. The globals are
 * shared with the original code, so they stay at their addresses in S4Editor.exe. The import slots are read at each use, so the
 * same DLL entries are called as before. GfxEngine.dll exports are stdcall members: the engine object is the first stack argument. */
#pragma once

#include <stdint.h>

#include "Original.hpp"
#include "gfx/GfxRenderConfiguration.hpp"
#include "msvc6.h"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace gfx {

/* GfxEngine.dll, IGfxEngine: the signatures of the exports that use the render configuration and the surfaces */
using RebuildRenderEnvironmentFunction = bool(CC_STDCALL *)(void *engine, GfxRenderConfiguration configuration);
using SetVisibilityOfGuiSurfaceFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, bool visible);

/* 0x46CE60: the IGfxEngine object, passed as the first stack argument of the GfxEngine.dll exports */
inline void *&GfxEngineObject() { return OriginalGlobal<void *>(0x46CE60); }

/* 0x46CE5E: a byte flag, tested with test al, al: while it is set, the engine is not asked to rebuild the environment */
inline uint8_t &GfxInhibited() { return OriginalGlobal<uint8_t>(0x46CE5E); }

/* 0x46CDAC: the window handle that ClientToScreen converts from (guess: the main window of the editor) */
inline void *&RenderWindowHandle() { return OriginalGlobal<void *>(0x46CDAC); }

/* 0x475128: the second argument of the last call of 0x417AE0 that passed the test on the third argument (written there; the
 * readers, if any, are not known yet) */
inline int32_t &LastSecondArgument() { return OriginalGlobal<int32_t>(0x475128); }

/* 0x485230: the third argument of the last call of 0x417AE0 that passed the test on the third argument (same as above) */
inline int32_t &LastThirdArgument() { return OriginalGlobal<int32_t>(0x485230); }

/* 0x456F00: the render configuration (see GfxRenderConfiguration) */
inline GfxRenderConfiguration &RenderConfiguration() {
    static GfxRenderConfiguration configuration = {1, 69, 1, 0, 100, 100, 10, 10, 0, 0};
    return configuration;
}

/* the GfxEngine.dll exports, resolved by name (imports/GfxEngineImports.hpp) */
inline RebuildRenderEnvironmentFunction RebuildRenderEnvironment() {
    return ::editor::imports::gfxengine::RebuildRenderEnvironment();
}
inline SetVisibilityOfGuiSurfaceFunction SetVisibilityOfGuiSurface() {
    return ::editor::imports::gfxengine::SetVisibilityOfGuiSurface();
}

} // namespace gfx
} // namespace editor
