/* engine/IGuiEngine.cpp - the GUI engine's interface on the rebuilt functions (engine/guiengine). The one object of the class
 * has no fields: the state is in engine/guiengine/GuiEngineGlobals.hpp. */
#include "engine/guiengine/GuiRenderDialog.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/RebuiltGuiEngine.hpp"

namespace engine {

using guiengine::RebuiltGuiEngine;

uint32_t IGuiEngine::InterfaceVersion()
{
    return RebuiltGuiEngine::GetGuiInterfaceVersion();
}

IGuiEngine *IGuiEngine::Construct(void *block)
{
    return static_cast<IGuiEngine *>(RebuiltGuiEngine::ctor(block));
}

void IGuiEngine::Destruct()
{
    RebuiltGuiEngine::dtor(this);
}

void *IGuiEngine::EventProcedure()
{
    return reinterpret_cast<void *>(&guiengine::GuiEventProc::Proc);
}

bool IGuiEngine::Init(IGfxEngine *gfx, void *gfxManager, void *guiSet, GuiDialog dialog, GuiDialogProc proc, int language)
{
    return RebuiltGuiEngine::Init(this, gfx, gfxManager, guiSet, DialogNumber(dialog), proc, language);
}

void IGuiEngine::Resize(int x, int y, int w, int h)
{
    RebuiltGuiEngine::Resize(this, x, y, w, h);
}

bool IGuiEngine::RenderGui()
{
    return RebuiltGuiEngine::RenderGui(this);
}

bool IGuiEngine::OpenDialog(GuiDialog dialog, GuiDialogProc proc)
{
    return RebuiltGuiEngine::OpenDialog(this, engine::DialogNumber(dialog), proc);
}

bool IGuiEngine::CloseDialog(GuiDialog dialog)
{
    return RebuiltGuiEngine::CloseDialog(this, engine::DialogNumber(dialog));
}

void IGuiEngine::EnableTooltipsExt(bool enable)
{
    RebuiltGuiEngine::EnableTooltipsExt(this, enable);
}

int IGuiEngine::GetWrapPosition(GuiDialog dialog, int ctrl)
{
    return RebuiltGuiEngine::GetWrapPosition(this, engine::DialogNumber(dialog), ctrl);
}

bool IGuiEngine::SetText(GuiDialog dialog, int ctrl, const char *text)
{
    return RebuiltGuiEngine::SetText(this, engine::DialogNumber(dialog), ctrl, text);
}

bool IGuiEngine::SetControlVisibility(GuiDialog dialog, int ctrl, bool visible)
{
    return RebuiltGuiEngine::SetControlVisibility(this, engine::DialogNumber(dialog), ctrl, visible);
}

void IGuiEngine::SetExtraFigure(GuiDialog dialog, const guiengine::GuiExtraFigure &figure)
{
    guiengine::GuiRenderDialog::SetExtraFigure(engine::DialogNumber(dialog), figure);
}

bool IGuiEngine::SetFontTemplate(GuiDialog dialog, int ctrl, int font)
{
    return RebuiltGuiEngine::SetFontTemplate(this, engine::DialogNumber(dialog), ctrl, font);
}

bool IGuiEngine::SetImages(GuiDialog dialog, int ctrl, int image, int image2)
{
    return RebuiltGuiEngine::SetImages(this, engine::DialogNumber(dialog), ctrl, image, image2);
}

bool IGuiEngine::SetSliderPosition(GuiDialog dialog, int ctrl, int value)
{
    return RebuiltGuiEngine::SetSliderPosition(this, engine::DialogNumber(dialog), ctrl, value);
}

bool IGuiEngine::SetTooltipID(GuiDialog dialog, int ctrl, int text, int text2)
{
    return RebuiltGuiEngine::SetTooltipID(this, engine::DialogNumber(dialog), ctrl, text, text2);
}

bool IGuiEngine::EnableControl(GuiDialog dialog, int ctrl, bool enable)
{
    return RebuiltGuiEngine::EnableControl(this, engine::DialogNumber(dialog), ctrl, enable);
}

bool IGuiEngine::SelectControl(GuiDialog dialog, int ctrl, bool select)
{
    return RebuiltGuiEngine::SelectControl(this, engine::DialogNumber(dialog), ctrl, select);
}

bool IGuiEngine::ResetRadioGroup(GuiDialog dialog, int ctrl)
{
    return RebuiltGuiEngine::ResetRadioGroup(this, engine::DialogNumber(dialog), ctrl);
}

bool IGuiEngine::SetEditProperties(GuiDialog dialog, int ctrl, uint8_t maxLen, guiengine::EditFlags flags)
{
    return RebuiltGuiEngine::SetEditProperties(this, engine::DialogNumber(dialog), ctrl, maxLen, flags);
}

bool IGuiEngine::SetTooltip(const char *text)
{
    return RebuiltGuiEngine::SetTooltip(this, text);
}

bool IGuiEngine::SetTooltipExt(const char *text)
{
    return RebuiltGuiEngine::SetTooltipExt(this, text);
}

bool IGuiEngine::SetUserLogoImage(GuiDialog dialog, int ctrl, int image)
{
    return RebuiltGuiEngine::SetUserLogoImage(this, engine::DialogNumber(dialog), ctrl, image);
}

void IGuiEngine::EnableEventInput(bool enable)
{
    RebuiltGuiEngine::EnableEventInput(this, enable);
}

const char * IGuiEngine::GetText(GuiDialog dialog, int ctrl)
{
    return RebuiltGuiEngine::GetText(this, engine::DialogNumber(dialog), ctrl);
}

bool IGuiEngine::EraseOwnerImage(GuiDialog dialog, int ctrl)
{
    return RebuiltGuiEngine::EraseOwnerImage(this, engine::DialogNumber(dialog), ctrl);
}

bool IGuiEngine::LockOwnerImage(GuiDialog dialog, int ctrl, void *rect, uint16_t **pixels, unsigned *pitch)
{
    return RebuiltGuiEngine::LockOwnerImage(this, engine::DialogNumber(dialog), ctrl, static_cast<int32_t *>(rect), pixels, reinterpret_cast<uint32_t *>(pitch));
}

bool IGuiEngine::UnlockOwnerImage(GuiDialog dialog, int ctrl)
{
    return RebuiltGuiEngine::UnlockOwnerImage(this, engine::DialogNumber(dialog), ctrl);
}

bool IGuiEngine::MoveDialog(GuiDialog dialog, int x, int y)
{
    return RebuiltGuiEngine::MoveDialog(this, engine::DialogNumber(dialog), x, y);
}

bool IGuiEngine::GetDialogRect(GuiDialog dialog, Rectangle *rectangle)
{
    return RebuiltGuiEngine::GetDialogRect(this, engine::DialogNumber(dialog), rectangle);
}

void IGuiEngine::SetDlgToIgnore(GuiDialog dialog, bool ignore)
{
    RebuiltGuiEngine::SetDlgToIgnore(this, engine::DialogNumber(dialog), ignore);
}

int32_t IGuiEngine::GetSliderPosition(GuiDialog dialog, int ctrl)
{
    return RebuiltGuiEngine::GetSliderPosition(this, engine::DialogNumber(dialog), ctrl);
}

void IGuiEngine::SetCtrlStatusCallback(void *callback)
{
    RebuiltGuiEngine::SetCtrlStatusCallback(this, reinterpret_cast<guiengine::GuiStatusCallback>(callback));
}

} /* namespace engine */
