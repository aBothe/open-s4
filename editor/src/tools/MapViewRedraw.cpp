/* MapViewRedraw.cpp - 0x417BA0. */
#include "tools/MapViewRedraw.hpp"

#include <windows.h>

#include "Original.hpp"
#include "tools/ToolGlobals.hpp"
#include "views/MapMarks.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace tools {

bool CC_CDECL MapViewRedraw::Redraw(int32_t offsetX, int32_t offsetY) {
    if (OriginalGlobal<uint8_t>(0x46CE5E) != 0) {
        return true;
    }
    void *&engine = OriginalGlobal<void *>(0x46CE60);
    if (OriginalGlobal<void *>(0x48DB10) == nullptr || engine == nullptr) {
        return false;
    }
    views::S4R_RefreshMapMarks(MapWidthGlobal(), 0);
    /* IGfxEngine::SetScrollOffsets, EnableMiniMap and RenderFrame, from the editor's import table (stdcall) */
    ::editor::imports::gfxengine::SetScrollOffsets()(engine, offsetX, offsetY);

    auto enableMiniMap = ::editor::imports::gfxengine::EnableMiniMap();
    HWND miniMap = OriginalGlobal<HWND>(0x46CDBC);
    if (miniMap != nullptr) {
        POINT origin = {0, 0};
        ClientToScreen(miniMap, &origin);
        enableMiniMap(engine, true, origin.x, origin.y, OriginalGlobal<HWND>(0x46CDBC));
    } else {
        enableMiniMap(engine, false, 0, 0, nullptr);
    }
    bool rendered = ::editor::imports::gfxengine::RenderFrame()(engine, false, true);
    OriginalGlobal<uint8_t>(0x48DB14) = 1;
    return rendered;
}

} // namespace tools
} // namespace editor
