/* engine/IGuiEngine.cpp - the GUI engine's interface on the rebuilt functions (engine/guiengine). The one object of the class
 * has no fields: the state is in engine/guiengine/GuiEngineGlobals.hpp. */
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

bool IGuiEngine::Init(IGfxEngine *gfx, void *gfxManager, void *guiSet, int dialog, GuiDialogProc proc, int language)
{
    return RebuiltGuiEngine::Init(this, gfx, gfxManager, guiSet, dialog, proc, language);
}

void IGuiEngine::Resize(int x, int y, int w, int h)
{
    RebuiltGuiEngine::Resize(this, x, y, w, h);
}

bool IGuiEngine::RenderGui()
{
    return RebuiltGuiEngine::RenderGui(this);
}

bool IGuiEngine::OpenDialog(int dialog, GuiDialogProc proc)
{
    return RebuiltGuiEngine::OpenDialog(this, dialog, proc);
}

bool IGuiEngine::CloseDialog(int dialog)
{
    return RebuiltGuiEngine::CloseDialog(this, dialog);
}

void IGuiEngine::EnableTooltipsExt(bool enable)
{
    RebuiltGuiEngine::EnableTooltipsExt(this, enable);
}

int IGuiEngine::GetWrapPosition(int dialog, int ctrl)
{
    return RebuiltGuiEngine::GetWrapPosition(this, dialog, ctrl);
}

bool IGuiEngine::SetText(int dialog, int ctrl, const char *text)
{
    return RebuiltGuiEngine::SetText(this, dialog, ctrl, text);
}

bool IGuiEngine::SetControlVisibility(int dialog, int ctrl, bool visible)
{
    return RebuiltGuiEngine::SetControlVisibility(this, dialog, ctrl, visible);
}

bool IGuiEngine::SetFontTemplate(int dialog, int ctrl, int font)
{
    return RebuiltGuiEngine::SetFontTemplate(this, dialog, ctrl, font);
}

bool IGuiEngine::SetImages(int dialog, int ctrl, int image, int image2)
{
    return RebuiltGuiEngine::SetImages(this, dialog, ctrl, image, image2);
}

bool IGuiEngine::SetSliderPosition(int dialog, int ctrl, int value)
{
    return RebuiltGuiEngine::SetSliderPosition(this, dialog, ctrl, value);
}

bool IGuiEngine::SetTooltipID(int dialog, int ctrl, int text, int text2)
{
    return RebuiltGuiEngine::SetTooltipID(this, dialog, ctrl, text, text2);
}

bool IGuiEngine::EnableControl(int dialog, int ctrl, bool enable)
{
    return RebuiltGuiEngine::EnableControl(this, dialog, ctrl, enable);
}

bool IGuiEngine::SelectControl(int dialog, int ctrl, bool select)
{
    return RebuiltGuiEngine::SelectControl(this, dialog, ctrl, select);
}

bool IGuiEngine::ResetRadioGroup(int dialog, int ctrl)
{
    return RebuiltGuiEngine::ResetRadioGroup(this, dialog, ctrl);
}

bool IGuiEngine::SetEditProperties(int dialog, int ctrl, uint8_t maxLen, guiengine::EditFlags flags)
{
    return RebuiltGuiEngine::SetEditProperties(this, dialog, ctrl, maxLen, flags);
}

bool IGuiEngine::SetTooltip(const char *text)
{
    return RebuiltGuiEngine::SetTooltip(this, text);
}

bool IGuiEngine::SetTooltipExt(const char *text)
{
    return RebuiltGuiEngine::SetTooltipExt(this, text);
}

bool IGuiEngine::SetUserLogoImage(int dialog, int ctrl, int image)
{
    return RebuiltGuiEngine::SetUserLogoImage(this, dialog, ctrl, image);
}

void IGuiEngine::EnableEventInput(bool enable)
{
    RebuiltGuiEngine::EnableEventInput(this, enable);
}

const char * IGuiEngine::GetText(int dialog, int ctrl)
{
    return RebuiltGuiEngine::GetText(this, dialog, ctrl);
}

bool IGuiEngine::EraseOwnerImage(int dialog, int ctrl)
{
    return RebuiltGuiEngine::EraseOwnerImage(this, dialog, ctrl);
}

bool IGuiEngine::LockOwnerImage(int dialog, int ctrl, void *rect, uint16_t **pixels, unsigned *pitch)
{
    return RebuiltGuiEngine::LockOwnerImage(this, dialog, ctrl, static_cast<int32_t *>(rect), pixels, reinterpret_cast<uint32_t *>(pitch));
}

bool IGuiEngine::UnlockOwnerImage(int dialog, int ctrl)
{
    return RebuiltGuiEngine::UnlockOwnerImage(this, dialog, ctrl);
}

bool IGuiEngine::MoveDialog(int dialog, int x, int y)
{
    return RebuiltGuiEngine::MoveDialog(this, dialog, x, y);
}

bool IGuiEngine::GetDialogRect(int dialog, Rectangle *rectangle)
{
    return RebuiltGuiEngine::GetDialogRect(this, dialog, rectangle);
}

void IGuiEngine::SetDlgToIgnore(int dialog, bool ignore)
{
    RebuiltGuiEngine::SetDlgToIgnore(this, dialog, ignore);
}

int32_t IGuiEngine::GetSliderPosition(int dialog, int ctrl)
{
    return RebuiltGuiEngine::GetSliderPosition(this, dialog, ctrl);
}

void IGuiEngine::SetCtrlStatusCallback(void *callback)
{
    RebuiltGuiEngine::SetCtrlStatusCallback(this, reinterpret_cast<guiengine::GuiStatusCallback>(callback));
}

} /* namespace engine */
