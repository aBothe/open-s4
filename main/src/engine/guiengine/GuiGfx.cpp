/* GuiGfx.cpp - the GfxEngine calls of GuiEngine2 (see GuiImports.hpp), made on the rebuilt engine directly instead of
 * through the import slots of GuiEngine2.dll. */
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

using engine::gfxengine::RebuiltGfxEngine;

static RebuiltGfxEngine *Gfx(void *gfx)
{
    return RebuiltGfxEngine::From(static_cast<IGfxEngine *>(gfx));
}

bool GUI_DestroyGuiSurface(void *gfx, int32_t surface) { return Gfx(gfx)->DestroyGuiSurface(surface); }
bool GUI_EndWriteToSurface(void *, int32_t surface) { return RebuiltGfxEngine::EndWriteToSurface(surface); }

uint16_t *GUI_BeginWriteToSurface(void *, int32_t surface, uint32_t *pitch)
{
    return reinterpret_cast<uint16_t *>(uintptr_t(
        RebuiltGfxEngine::BeginWriteToSurface(surface, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pitch)))));
}

bool GUI_SetGuiSurfacePosition(void *gfx, int32_t surface, int32_t x, int32_t y)
{
    return Gfx(gfx)->SetGuiSurfacePosition(surface, x, y);
}

bool GUI_SetVisibilityOfGuiSurface(void *gfx, int32_t surface, bool visible)
{
    return Gfx(gfx)->SetVisibilityOfGuiSurface(surface, visible ? 1 : 0);
}

int32_t GUI_CreateGuiSurface(void *gfx, int32_t surface, const void *description)
{
    return Gfx(gfx)->CreateGuiSurface(
        surface, static_cast<GfxGuiSurfaceDescription *>(const_cast<void *>(description)));
}

bool GUI_GetGuiSurfaceDC(void *, int32_t surface, HDC *dc) { return RebuiltGfxEngine::GetGuiSurfaceDC(surface, dc); }
bool GUI_ReleaseGuiSurfaceDC(void *, int32_t surface, HDC dc) { return RebuiltGfxEngine::ReleaseGuiSurfaceDC(surface, dc); }

bool GUI_SolidColorFillGuiSurface(void *, int32_t surface, uint32_t red, uint32_t green, uint32_t blue)
{
    return RebuiltGfxEngine::SolidColorFillGuiSurface(surface, red, green, blue);
}

bool GUI_SolidColorFillGuiSurfaceRect(void *, int32_t surface, uint32_t red, uint32_t green, uint32_t blue, uint32_t left,
                                      uint32_t top, uint32_t right, uint32_t bottom)
{
    return RebuiltGfxEngine::SolidColorFillGuiSurfaceRect(surface, red, green, blue, left, top, right, bottom);
}

int32_t GUI_GetGfxMode(void *gfx) { return Gfx(gfx)->GetGfxMode(); }
int32_t GUI_GetOutputWidth(void *gfx) { return Gfx(gfx)->GetOutputWidth(); }
int32_t GUI_GetOutputHeight(void *gfx) { return Gfx(gfx)->GetOutputHeight(); }
bool GUI_IsGfxEngineRebuilded(void *gfx) { return Gfx(gfx)->IsGfxEngineRebuilded(); }
uint16_t GUI_ConvertRgbToHicol(int32_t red, int32_t green, int32_t blue) { return RebuiltGfxEngine::ConvertRgbToHicol(red, green, blue); }
uint32_t GUI_GetGfxInterfaceVersion() { return RebuiltGfxEngine::InterfaceVersion(); }
void GUI_SetWidthOfLeftGuiBorder(void *gfx, int32_t width) { Gfx(gfx)->SetWidthOfLeftGuiBorder(static_cast<uint32_t>(width)); }

} /* namespace engine::guiengine */
