/* TooltipWidget.cpp - the two tooltip members (0x18807B10, 0x18807F20), verified against the listing. */
#include <string.h>
#include "engine/guiengine/TooltipWidget.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

/* 0x18807B10 (thiscall, ret 4): n = min(strlen(src), 0x12B); strncpy(text, src, n); text[n] = 0 */
void TooltipWidget::SetText(const char *src)
{
    size_t n = strlen(src);
    if (n > 0x12B)
        n = 0x12B;
    GUI_strncpy(text, src, n);
    text[n] = 0;
}

/* 0x18807F20 (thiscall, ret 0): no surface -> false. Else gfx = the gfx handle; null -> false. Hide the surface, destroy it;
 * a failed destroy traces "GUI ENGINE: Cannot delete tooltip surface!" and returns false; success clears hasSurface. */
bool TooltipWidget::ReleaseSurface()
{
    if (hasSurface == 0)
        return false;
    void *gfx = GuiHandle;
    if (gfx == nullptr)
        return false;
    GUI_SetVisibilityOfGuiSurface(gfx, surfaceId, false);
    if (!GUI_DestroyGuiSurface(gfx, surfaceId)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot delete tooltip surface!");
        return false;
    }
    hasSurface = 0;
    return true;
}

void CC_CDECL TooltipWidget::ReleasePlainAtExit()
{
    PlainTooltip.ReleaseSurface();
}

void CC_CDECL TooltipWidget::ReleaseExtAtExit()
{
    ExtTooltip.ReleaseSurface();
}

} /* namespace engine::guiengine */

/* hook thunks (the original entries call these; the member functions do the work) */
void CC_THISCALL TooltipWidget_SetText(engine::guiengine::TooltipWidget *self, const char *src)
{
    self->SetText(src);
}

bool CC_THISCALL TooltipWidget_ReleaseSurface(engine::guiengine::TooltipWidget *self)
{
    return self->ReleaseSurface();
}
