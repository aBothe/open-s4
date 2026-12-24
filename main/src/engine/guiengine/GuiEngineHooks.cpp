/* GuiEngineHooks.cpp - the hook table of GuiEngine2.dll. Each entry: original entry, the first 5 bytes of the original (checked
 * before anything is written), the rebuilt function and the S4REBUILD_SKIP tag. */
#include <stdint.h>
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/guiengine/RebuiltGuiEngine.hpp"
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
    {0x18807220, {0x56, 0x8B, 0xF1, 0x57, 0x33}, (void *)RebuiltGuiEngine::ctor, "GuiEngine::RebuiltGuiEngine::IGuiEngine"},
    {0x18807270, {0x53, 0x8B, 0x1D, 0x08, 0x90}, (void *)RebuiltGuiEngine::dtor, "GuiEngine::RebuiltGuiEngine::~IGuiEngine"},
    {0x188072D0, {0x51, 0x53, 0x55, 0x8B, 0x2D}, (void *)RebuiltGuiEngine::InitShadeTables, "GuiEngine::RebuiltGuiEngine::InitShadeTables"},
    {0x188028D0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)RebuiltGuiEngine::CopyAssign, "GuiEngine::RebuiltGuiEngine::operator="},
    {0x188028E0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::GetText, "GuiEngine::RebuiltGuiEngine::GetText"},
    {0x188029B0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetFontTemplate, "GuiEngine::RebuiltGuiEngine::SetFontTemplate"},
    {0x18802B30, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetTooltipID, "GuiEngine::RebuiltGuiEngine::SetTooltipID"},
    {0x18802D00, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetUserLogoImage, "GuiEngine::RebuiltGuiEngine::SetUserLogoImage"},
    {0x18802D80, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetImages, "GuiEngine::RebuiltGuiEngine::SetImages"},
    {0x18803320, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::GetSliderPosition, "GuiEngine::RebuiltGuiEngine::GetSliderPosition"},
    {0x18803870, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetEditProperties, "GuiEngine::RebuiltGuiEngine::SetEditProperties"},
    {0x18803920, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetDlgToIgnore, "GuiEngine::RebuiltGuiEngine::SetDlgToIgnore"},
    {0x188035B0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::GetDialogRect, "GuiEngine::RebuiltGuiEngine::GetDialogRect"},
    {0x18807840, {0xB8, 0x78, 0x00, 0x00, 0x00}, (void *)RebuiltGuiEngine::GetGuiInterfaceVersion, "GuiEngine::GetGuiInterfaceVersion"},
    {0x188079D0, {0x8A, 0x44, 0x24, 0x08, 0x84}, (void *)RebuiltGuiEngine::EnableEventInput, "GuiEngine::RebuiltGuiEngine::EnableEventInput"},
    {0x188079F0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)RebuiltGuiEngine::EnableShortcuts, "GuiEngine::RebuiltGuiEngine::EnableShortcuts"},
    {0x188026C0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetText, "GuiEngine::RebuiltGuiEngine::SetText"},
    {0x18802970, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)RebuiltGuiEngine::SetTooltip, "GuiEngine::RebuiltGuiEngine::SetTooltip"},
    {0x18802A40, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)RebuiltGuiEngine::SetTooltipExt, "GuiEngine::RebuiltGuiEngine::SetTooltipExt"},
    {0x18802A80, {0xA0, 0x20, 0x1D, 0x81, 0x18}, (void *)RebuiltGuiEngine::EnableTooltipsExt, "GuiEngine::RebuiltGuiEngine::EnableTooltipsExt"},
    {0x18802BC0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::EnableControl, "GuiEngine::RebuiltGuiEngine::EnableControl"},
    {0x18802C80, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetControlVisibility, "GuiEngine::RebuiltGuiEngine::SetControlVisibility"},
    {0x188033A0, {0x53, 0x56, 0x57, 0x8B, 0x3D}, (void *)RebuiltGuiEngine::SelectControl, "GuiEngine::RebuiltGuiEngine::SelectControl"},
    {0x188034F0, {0x53, 0x56, 0x57, 0x8B, 0x3D}, (void *)RebuiltGuiEngine::ResetRadioGroup, "GuiEngine::RebuiltGuiEngine::ResetRadioGroup"},
    {0x188031E0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetSliderPosition, "GuiEngine::RebuiltGuiEngine::SetSliderPosition"},
    {0x18803710, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::GetWrapPosition, "GuiEngine::RebuiltGuiEngine::GetWrapPosition"},
    {0x18803630, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::SetDialogRect, "GuiEngine::RebuiltGuiEngine::SetDialogRect"},
    {0x188036B0, {0x8B, 0x0D, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::MoveDialog, "GuiEngine::RebuiltGuiEngine::MoveDialog"},
    {0x18802FD0, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)RebuiltGuiEngine::UnlockOwnerImage, "GuiEngine::RebuiltGuiEngine::UnlockOwnerImage"},
    {0x188039F0, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)RebuiltGuiEngine::OpenDialog, "GuiEngine::RebuiltGuiEngine::OpenDialog"},
    {0x18807860, {0x8B, 0x15, 0x08, 0x1B, 0x81}, (void *)RebuiltGuiEngine::CloseDialog, "GuiEngine::RebuiltGuiEngine::CloseDialog"},
    {0x18807850, {0x6A, 0xFF, 0xE8, 0x19, 0xC4}, (void *)RebuiltGuiEngine::RenderGui, "GuiEngine::RebuiltGuiEngine::RenderGui"},
    {0x18807460, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)RebuiltGuiEngine::SetCtrlStatusCallback, "GuiEngine::RebuiltGuiEngine::SetCtrlStatusCallback"},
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
