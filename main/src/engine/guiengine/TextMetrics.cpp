/* TextMetrics.cpp - 0x18807F80, the text measuring helper of GuiEngine2, verified against the listing. */
#include "engine/guiengine/TextMetrics.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

bool TextMetrics::Measure(int32_t font, const char *text, SIZE *size, int32_t skip, int32_t maxChars)
{
    HDC dc = GUI_CreateCompatibleDC(nullptr);
    if (dc == nullptr) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: No DC available!");
        return false;
    }
    const char *p = text;
    if (skip != 0)
        p = GUI_mbsninc(text, static_cast<size_t>(skip));
    size_t len = GUI_mbstrlen(p);
    if (maxChars >= 0 && static_cast<size_t>(maxChars) < len)
        len = static_cast<size_t>(maxChars);
    const char *end = GUI_mbsninc(p, len);
    int32_t bytes = static_cast<int32_t>(end - p);
    HGDIOBJ old = GUI_SelectObject(dc, static_cast<HGDIOBJ>(FontHandles()[font]));
    GUI_GetTextExtentPoint32A(dc, p, bytes, size);
    GUI_SelectObject(dc, old);
    GUI_DeleteDC(dc);
    return true;
}

} /* namespace engine::guiengine */

/* hook thunk: __cdecl (font, text, size, skip, maxChars) */
bool CC_CDECL TextMetrics_Measure(int32_t font, const char *text, SIZE *size, int32_t skip, int32_t maxChars)
{
    return engine::guiengine::TextMetrics::Measure(font, text, size, skip, maxChars);
}
