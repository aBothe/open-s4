/* GfxCursorPlacement.cpp - see GfxCursorPlacement.hpp */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxCursorPlacement.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

/* 0x18C10290 */
uint32_t GfxCursorPlacement::Set(GfxCursor &cursor, int x, int y, uint8_t visible)
{
    const int width = RenderConfig().width;
    const int height = RenderConfig().height;
    RECT &to = cursor.destination;
    RECT &from = cursor.source;
    cursor.visible = visible;
    to.left = x - 8;
    to.top = y - 8;
    to.right = x + 0x18;
    to.bottom = y + 0x18;
    /* eax of the original: the bottom edge until a clip replaces it */
    uint32_t last = static_cast<uint32_t>(to.bottom);
    from.left = 0;
    from.top = 0;
    from.right = GfxCursor::kSize;
    from.bottom = GfxCursor::kSize;
    if (to.bottom > height) {
        const int over = to.bottom - height;
        to.bottom = height;
        from.bottom = GfxCursor::kSize - over;
        last = static_cast<uint32_t>(GfxCursor::kSize - over);
    }
    if (to.right > width) {
        const int over = to.right - width;
        to.right = width;
        from.right = GfxCursor::kSize - over;
        last = static_cast<uint32_t>(over);
    }
    if (to.top < 0) {
        from.top = -to.top;
        last = static_cast<uint32_t>(-to.top);
        to.top = 0;
    }
    if (to.left < 0) {
        from.left = -to.left;
        last = static_cast<uint32_t>(-to.left);
        to.left = 0;
    }
    return last;
}

uint32_t CC_THISCALL S4R_GfxCursorPlacement_Set(GfxCursor *cursor, int x, int y, uint32_t visible)
{
    return GfxCursorPlacement::Set(*cursor, x, y, static_cast<uint8_t>(visible));
}

} // namespace engine::gfxengine
