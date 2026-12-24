/* GuiEngineHooks.cpp - the hook table of GuiEngine2.dll. Each entry: original entry, the first 5 bytes of the original (checked
 * before anything is written), the rebuilt function and the S4REBUILD_SKIP tag. */
#include <stdint.h>
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/guiengine/GuiEngineDialogs.hpp"
#include "engine/guiengine/GuiEngineExports.hpp"
#include "engine/guiengine/GuiEngineHooks.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/TextMetrics.hpp"
#include "engine/guiengine/TooltipWidget.hpp"

/* thunks defined in GuiControl.cpp, TooltipWidget.cpp and TextMetrics.cpp (the original entries are __cdecl / __thiscall) */
bool CC_CDECL GuiControl_SetFlag(engine::guiengine::GuiControl *c, uint8_t mask, uint8_t on);
bool CC_CDECL GuiControl_SelectRadio(engine::guiengine::GuiControl *c);
void CC_THISCALL TooltipWidget_SetText(engine::guiengine::TooltipWidget *self, const char *src);
bool CC_THISCALL TooltipWidget_ReleaseSurface(engine::guiengine::TooltipWidget *self);
bool CC_CDECL TextMetrics_Measure(int32_t font, const char *text, SIZE *size, int32_t skip, int32_t maxChars);

namespace {

using namespace engine::guiengine;

const engine::DllHook kGuiEngineHooks[] = {
    /* exports and constructor/destructor of IGuiEngine */
    {0x18807220, {0x56, 0x8B, 0xF1, 0x57, 0x33}, (void *)IGuiEngine_ctor, "GuiEngine::IGuiEngine::IGuiEngine"},
    {0x18807270, {0x53, 0x8B, 0x1D, 0x08, 0x90}, (void *)IGuiEngine_dtor, "GuiEngine::IGuiEngine::~IGuiEngine"},
    {0x188072D0, {0x51, 0x53, 0x55, 0x8B, 0x2D}, (void *)IGuiEngine_InitShadeTables, "GuiEngine::IGuiEngine::InitShadeTables"},
    {0x188028D0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)IGuiEngine_CopyAssign, "GuiEngine::IGuiEngine::operator="},
    {0x188028E0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_GetText, "GuiEngine::IGuiEngine::GetText"},
    {0x188029B0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetFontTemplate, "GuiEngine::IGuiEngine::SetFontTemplate"},
    {0x18802B30, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetTooltipID, "GuiEngine::IGuiEngine::SetTooltipID"},
    {0x18802D00, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetUserLogoImage, "GuiEngine::IGuiEngine::SetUserLogoImage"},
    {0x18802D80, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetImages, "GuiEngine::IGuiEngine::SetImages"},
    {0x18803320, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_GetSliderPosition, "GuiEngine::IGuiEngine::GetSliderPosition"},
    {0x18803870, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetEditProperties, "GuiEngine::IGuiEngine::SetEditProperties"},
    {0x18803920, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetDlgToIgnore, "GuiEngine::IGuiEngine::SetDlgToIgnore"},
    {0x188035B0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_GetDialogRect, "GuiEngine::IGuiEngine::GetDialogRect"},
    {0x18807840, {0xB8, 0x78, 0x00, 0x00, 0x00}, (void *)IGuiEngine_GetGuiInterfaceVersion, "GuiEngine::GetGuiInterfaceVersion"},
    {0x188079D0, {0x8A, 0x44, 0x24, 0x08, 0x84}, (void *)IGuiEngine_EnableEventInput, "GuiEngine::IGuiEngine::EnableEventInput"},
    {0x188079F0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)IGuiEngine_EnableShortcuts, "GuiEngine::IGuiEngine::EnableShortcuts"},
    {0x188026C0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetText, "GuiEngine::IGuiEngine::SetText"},
    {0x18802970, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)IGuiEngine_SetTooltip, "GuiEngine::IGuiEngine::SetTooltip"},
    {0x18802A40, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)IGuiEngine_SetTooltipExt, "GuiEngine::IGuiEngine::SetTooltipExt"},
    {0x18802A80, {0xA0, 0x20, 0x1D, 0x81, 0x18}, (void *)IGuiEngine_EnableTooltipsExt, "GuiEngine::IGuiEngine::EnableTooltipsExt"},
    {0x18802BC0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_EnableControl, "GuiEngine::IGuiEngine::EnableControl"},
    {0x18802C80, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetControlVisibility, "GuiEngine::IGuiEngine::SetControlVisibility"},
    {0x188033A0, {0x53, 0x56, 0x57, 0x8B, 0x3D}, (void *)IGuiEngine_SelectControl, "GuiEngine::IGuiEngine::SelectControl"},
    {0x188034F0, {0x53, 0x56, 0x57, 0x8B, 0x3D}, (void *)IGuiEngine_ResetRadioGroup, "GuiEngine::IGuiEngine::ResetRadioGroup"},
    {0x188031E0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetSliderPosition, "GuiEngine::IGuiEngine::SetSliderPosition"},
    {0x18803710, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_GetWrapPosition, "GuiEngine::IGuiEngine::GetWrapPosition"},
    {0x18803630, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_SetDialogRect, "GuiEngine::IGuiEngine::SetDialogRect"},
    {0x188036B0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_MoveDialog, "GuiEngine::IGuiEngine::MoveDialog"},
    {0x18802FD0, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)IGuiEngine_UnlockOwnerImage, "GuiEngine::IGuiEngine::UnlockOwnerImage"},
    {0x188039F0, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)IGuiEngine_OpenDialog, "GuiEngine::IGuiEngine::OpenDialog"},
    {0x18807860, {0x8B, 0x15, 0x08, 0x1B, 0x81}, (void *)IGuiEngine_CloseDialog, "GuiEngine::IGuiEngine::CloseDialog"},
    {0x18807850, {0x6A, 0xFF, 0xE8, 0x19, 0xC4}, (void *)IGuiEngine_RenderGui, "GuiEngine::IGuiEngine::RenderGui"},
    {0x18807460, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)IGuiEngine_SetCtrlStatusCallback, "GuiEngine::IGuiEngine::SetCtrlStatusCallback"},
    /* helpers that the original code also calls */
    {0x18806380, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)GuiControl_SetFlag, "GuiEngine::GuiControl::SetFlag"},
    {0x18806500, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)GuiControl_SelectRadio, "GuiEngine::GuiControl::SelectRadio"},
    {0x18807B10, {0x8B, 0x54, 0x24, 0x04, 0x53}, (void *)TooltipWidget_SetText, "GuiEngine::TooltipWidget::SetText"},
    {0x18807F20, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)TooltipWidget_ReleaseSurface, "GuiEngine::TooltipWidget::ReleaseSurface"},
    {0x18807F80, {0x53, 0x6A, 0x00, 0xFF, 0x15}, (void *)TextMetrics_Measure, "GuiEngine::TextMetrics::Measure"},
};

} /* namespace */

void S4R_InstallGuiEngineHooks()
{
    engine::InstallDllHooks("GuiEngine2.dll", 0x18800000, kGuiEngineHooks,
                            static_cast<unsigned>(sizeof kGuiEngineHooks / sizeof kGuiEngineHooks[0]));
}
