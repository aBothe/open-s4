/* GfxCursorPlacement.cpp - see GfxCursorPlacement.hpp */
#include "s4.h"
#include "engine/gfxengine/GfxCursorPlacement.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

/* 0x18C10290 */
void GfxCursorPlacement::Set(GfxCursor &cursor, int x, int y, bool visible)
{
    const int width = RenderConfig().width;
    const int height = RenderConfig().height;
    RECT &to = cursor.destination;
    RECT &from = cursor.source;
    cursor.visible = visible ? 1 : 0;
    to.left = x - 8;
    to.top = y - 8;
    to.right = x + 0x18;
    to.bottom = y + 0x18;
    from.left = 0;
    from.top = 0;
    from.right = GfxCursor::kSize;
    from.bottom = GfxCursor::kSize;
    if (to.bottom > height) {
        const int over = to.bottom - height;
        to.bottom = height;
        from.bottom = GfxCursor::kSize - over;
    }
    if (to.right > width) {
        const int over = to.right - width;
        to.right = width;
        from.right = GfxCursor::kSize - over;
    }
    if (to.top < 0) {
        from.top = -to.top;
        to.top = 0;
    }
    if (to.left < 0) {
        from.left = -to.left;
        to.left = 0;
    }
}

} // namespace engine::gfxengine
