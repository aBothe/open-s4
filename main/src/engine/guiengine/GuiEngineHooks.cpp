/* GuiEngineHooks.cpp - the hook table of GuiEngine2.dll. Each entry: original entry, the first 5 bytes of the original (checked
 * before anything is written), the rebuilt function and the S4REBUILD_SKIP tag. */
#include <stdint.h>
#include <string.h>
#include "s4.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/GuiEngineHooks.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/TextMetrics.hpp"
#include "engine/guiengine/TooltipWidget.hpp"
#include "engine/guiengine/blit/PaletteBlit.hpp"
#include "engine/guiengine/GuiTooltipDraw.hpp"
#include "engine/guiengine/GuiRenderDialog.hpp"
#include "engine/guiengine/blit/GuiBlitA.hpp"
#include "engine/guiengine/blit/GuiBlitB.hpp"
#include "engine/guiengine/blit/GuiBlitC.hpp"
#include "engine/guiengine/blit/GuiBlitCopy.hpp"
#include "engine/guiengine/blit/GuiBlitZeroRle.hpp"
#include "engine/guiengine/GuiRenderControl.hpp"
#include "engine/guiengine/GuiEventHit.hpp"
#include "engine/guiengine/GuiHelperThunks.hpp"

/* thunks defined in GuiControl.cpp, TooltipWidget.cpp and TextMetrics.cpp (the original entries are __cdecl / __thiscall) */
bool CC_CDECL GuiControl_SetFlag(engine::guiengine::GuiControl *c, uint8_t mask, uint8_t on);
bool CC_CDECL GuiControl_SelectRadio(engine::guiengine::GuiControl *c);
void CC_THISCALL TooltipWidget_SetText(engine::guiengine::TooltipWidget *self, const char *src);
bool CC_THISCALL TooltipWidget_ReleaseSurface(engine::guiengine::TooltipWidget *self);
void CC_CDECL GuiControl_MeasureCharWidths(engine::guiengine::GuiControl *c);
void CC_CDECL GuiControl_WrapText(engine::guiengine::GuiControl *c, int32_t mode);
bool CC_CDECL GuiControl_SetEditCaret(engine::guiengine::GuiControl *c, int32_t x);
bool CC_CDECL TextMetrics_Measure(int32_t font, const char *text, SIZE *size, int32_t skip, int32_t maxChars);
void CC_CDECL PaletteBlit_CopyRows(int32_t srcBase, int32_t srcStride, int32_t srcX, int32_t srcRow, int32_t width, int32_t height,
                                   int32_t dstBase, int32_t dstStride, int32_t dstX, int32_t dstRow, int32_t palette);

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
    {0x18806600, {0x83, 0xEC, 0x38, 0x53, 0x8B}, (void *)GuiControl_MeasureCharWidths, "GuiEngine::GuiControl::MeasureCharWidths"},
    {0x18806F30, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)GuiControl_SetEditCaret, "GuiEngine::GuiControl::SetEditCaret"},
    {0x18806910, {0x83, 0xEC, 0x08, 0x33, 0xC0}, (void *)GuiControl_WrapText, "GuiEngine::GuiControl::WrapText"},
    {0x188075D0, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)RebuiltGuiEngine::Init, "GuiEngine::RebuiltGuiEngine::Init"},
    {0x18807450, {0xE8, 0x1B, 0x00, 0x00, 0x00}, (void *)RebuiltGuiEngine::Resize, "GuiEngine::RebuiltGuiEngine::Resize"},
    {0x18807470, {0xA1, 0xC8, 0x1B, 0x81, 0x18}, (void *)RebuiltGuiEngine::ResizeSurfaces, "GuiEngine::RebuiltGuiEngine::ResizeSurfaces"},
    {0x18801000, {0x56, 0x33, 0xC9, 0x33, 0xF6}, (void *)RebuiltGuiEngine::BuildRampTables, "GuiEngine::RebuiltGuiEngine::BuildRampTables"},
    {0x18802E20, {0x8B, 0x44, 0x24, 0x10, 0x81}, (void *)RebuiltGuiEngine::LockOwnerImage, "GuiEngine::RebuiltGuiEngine::LockOwnerImage"},
    {0x18803070, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)RebuiltGuiEngine::EraseOwnerImage, "GuiEngine::RebuiltGuiEngine::EraseOwnerImage"},
    /* the event procedure (export GuiEngine2_EventProc) */
    {0x18804B60, {0xA1, 0x08, 0x1B, 0x81, 0x18}, (void *)GuiEventProc::Proc, "GuiEngine::GuiEventProc::Proc"},
    /* helpers that the original code also calls */
    {0x18806380, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)GuiControl_SetFlag, "GuiEngine::GuiControl::SetFlag"},
    {0x18806500, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)GuiControl_SelectRadio, "GuiEngine::GuiControl::SelectRadio"},
    {0x18807B10, {0x8B, 0x54, 0x24, 0x04, 0x53}, (void *)TooltipWidget_SetText, "GuiEngine::TooltipWidget::SetText"},
    {0x18807F20, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)TooltipWidget_ReleaseSurface, "GuiEngine::TooltipWidget::ReleaseSurface"},
    /* the atexit stubs of the DLL's two tooltip records: they release the rebuild's records instead */
    {0x18807AB0, {0xB9, 0x30, 0x1D, 0x81, 0x18}, (void *)TooltipWidget::ReleasePlainAtExit, "GuiEngine::TooltipWidget::ReleasePlainAtExit"},
    {0x18807AF0, {0xB9, 0xD8, 0x1B, 0x81, 0x18}, (void *)TooltipWidget::ReleaseExtAtExit, "GuiEngine::TooltipWidget::ReleaseExtAtExit"},
    {0x18807F80, {0x53, 0x6A, 0x00, 0xFF, 0x15}, (void *)TextMetrics_Measure, "GuiEngine::TextMetrics::Measure"},
    {0x18802150, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, (void *)PaletteBlit_CopyRows, "GuiEngine::PaletteBlit::CopyRows"},
    {0x18803C70, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_GuiRenderDialog_Render, "GuiEngine::GuiRenderDialog::Render (0x18803C70)"},
    {0x18808020, {0x83, 0xEC, 0x30, 0x53, 0x55}, (void *)S4R_TooltipDraw_ShowForDialog, "GuiEngine::TooltipDraw::ShowForDialog (0x18808020)"},
    {0x188010B0, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitCopy::CopyWordRows), "GuiEngine::GuiBlitCopy::CopyWordRows (0x188010B0)"},
    {0x18801260, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitZeroRle::Decode), "GuiEngine::GuiBlitZeroRle::Decode (0x18801260)"},
    {0x18801670, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitA::RlePalette), "GuiEngine::GuiBlitA::RlePalette (0x18801670)"},
    {0x18801810, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitA::RleRemapRgb555), "GuiEngine::GuiBlitA::RleRemapRgb555 (0x18801810)"},
    {0x188019F0, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitA::RleRemapRgb565), "GuiEngine::GuiBlitA::RleRemapRgb565 (0x188019F0)"},
    {0x18801BD0, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitB::BlitRle555Grey), "GuiEngine::GuiBlitB::BlitRle555Grey (0x18801BD0)"},
    {0x18801DA0, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitB::BlitRle565Grey), "GuiEngine::GuiBlitB::BlitRle565Grey (0x18801DA0)"},
    {0x18801F70, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitB::FrameRect16), "GuiEngine::GuiBlitB::FrameRect16 (0x18801F70)"},
    {0x18802030, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitC::FillRowSpan), "GuiEngine::GuiBlitC::FillRowSpan (0x18802030)"},
    {0x188020C0, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitC::FillColumnSpan), "GuiEngine::GuiBlitC::FillColumnSpan (0x188020C0)"},
    {0x188023D0, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitC::FillDitheredRows), "GuiEngine::GuiBlitC::FillDitheredRows (0x188023D0)"},
    {0x18802510, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(engine::guiengine::blit::GuiBlitC::FillCheckeredRows), "GuiEngine::GuiBlitC::FillCheckeredRows (0x18802510)"},
    {0x188040E0, {0x81, 0xEC, 0xE0, 0x04, 0x00}, reinterpret_cast<void *>(engine::guiengine::GuiRenderControl::Draw), "GuiEngine::GuiRenderControl::Draw (0x188040E0)"},
    {0x18804820, {0x81, 0xEC, 0xA4, 0x00, 0x00}, reinterpret_cast<void *>(engine::guiengine::GuiRenderDialog::DrawControlText), "GuiEngine::GuiRenderDialog::DrawControlText (0x18804820)"},
    {0x18805FF0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, reinterpret_cast<void *>(engine::guiengine::GuiEventHit::FindControlAt), "GuiEngine::GuiEventHit::FindControlAt (0x18805FF0)"},
    {0x188061E0, {0x8B, 0x44, 0x24, 0x0C, 0x53}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEventHit_FindOpenedDialogAt), "GuiEngine::GuiEventHit::FindOpenedDialogAt (0x188061E0)"},
    {0x18806260, {0x8B, 0x15, 0x08, 0x1B, 0x81}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEventHit_OwnerMaskHit), "GuiEngine::GuiEventHit::OwnerMaskHit (0x18806260)"},
    {0x18806720, {0x81, 0xEC, 0x34, 0x01, 0x00}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEventHit_RemoveCharAt), "GuiEngine::GuiEventHit::RemoveCharAt (0x18806720)"},
    {0x18806800, {0x81, 0xEC, 0x38, 0x01, 0x00}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEventHit_InsertCharAt), "GuiEngine::GuiEventHit::InsertCharAt (0x18806800)"},
    {0x18806A40, {0x83, 0xEC, 0x08, 0x8B, 0x44}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEditKeys_CopySliderValuesToCharCount), "GuiEngine::GuiEditKeys::CopySliderValuesToCharCount (0x18806A40)"},
    {0x18806AF0, {0x83, 0xEC, 0x08, 0x53, 0x8B}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEditKeys_RestoreSliderValuesFromCharCount), "GuiEngine::GuiEditKeys::RestoreSliderValuesFromCharCount (0x18806AF0)"},
    {0x18806BE0, {0x83, 0xEC, 0x10, 0x53, 0x55}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEditKeys_ShiftSliderValue), "GuiEngine::GuiEditKeys::ShiftSliderValue (0x18806BE0)"},
    {0x18806DA0, {0x51, 0x53, 0x55, 0x56, 0x8B}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEditKeys_NormalizeSliderGroup), "GuiEngine::GuiEditKeys::NormalizeSliderGroup (0x18806DA0)"},
    {0x18806EB0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEditKeys_HasMovableSliderGroup), "GuiEngine::GuiEditKeys::HasMovableSliderGroup (0x18806EB0)"},
    {0x18807060, {0x8B, 0x44, 0x24, 0x04, 0x8A}, reinterpret_cast<void *>(engine::guiengine::S4R_GuiEditKeys_IsAcceptedEditChar), "GuiEngine::GuiEditKeys::IsAcceptedEditChar (0x18807060)"},
    {0x18807B50, {0x8B, 0xD1, 0x57, 0xB9, 0x4B}, reinterpret_cast<void *>(engine::guiengine::S4R_TooltipDraw_ConstructPlain), "GuiEngine::TooltipDraw::ConstructPlain (0x18807B50)"},
    {0x18807BD0, {0x83, 0xEC, 0x34, 0x53, 0x55}, reinterpret_cast<void *>(engine::guiengine::S4R_TooltipDraw_ShowAt), "GuiEngine::TooltipDraw::ShowAt (0x18807BD0)"},
    {0x18808350, {0x83, 0xEC, 0x2C, 0x56, 0x57}, reinterpret_cast<void *>(engine::guiengine::S4R_TooltipDraw_RepaintForDialog), "GuiEngine::TooltipDraw::RepaintForDialog (0x18808350)"},
};

/* The code of GuiEngine2.dll that the rebuild replaces, [from, to): the blits, the exports, OpenDialog, the renderers, the
 * event procedure with its helpers and the tooltips. Not in it: the static initializers and atexit thunks between these
 * ranges and the CRT from 0x18808520 on. */
struct CodeRange {
    uintptr_t from, to;
};
const CodeRange kReplacedCode[] = {
    {0x18801000, 0x18803970}, {0x188039F0, 0x188071A0}, {0x18807220, 0x18807A00}, {0x18807B10, 0x18808520},
};

/* Fills the replaced code with int3, so that a remaining call into it faults instead of running unnoticed. The jumps of the
 * hooks stay. Off with S4REBUILD_GUIWIPE=0 and when S4REBUILD_SKIP leaves out a GuiEngine hook. */
bool WipeReplacedCode()
{
    char value[4] = {};
    if (GetEnvironmentVariableA("S4REBUILD_GUIWIPE", value, sizeof value) != 0 && value[0] == '0')
        return false;
    static char skip[32768];
    GetEnvironmentVariableA("S4REBUILD_SKIP", skip, sizeof skip);
    if (strstr(skip, "GuiEngine::") != nullptr)
        return false;
    unsigned wiped = 0;
    for (const CodeRange &range : kReplacedCode) {
        DWORD old = 0;
        if (!VirtualProtect(reinterpret_cast<void *>(range.from), range.to - range.from, PAGE_EXECUTE_READWRITE, &old))
            continue;
        for (uintptr_t at = range.from; at < range.to; ++at) {
            bool hookJump = false;
            for (const engine::DllHook &hook : kGuiEngineHooks)
                hookJump = hookJump || (at >= hook.addr && at < hook.addr + 5);
            if (!hookJump) {
                *reinterpret_cast<uint8_t *>(at) = 0xCC;
                ++wiped;
            }
        }
        VirtualProtect(reinterpret_cast<void *>(range.from), range.to - range.from, old, &old);
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    S4R_Log("GuiEngine2.dll: %u bytes of original code wiped", wiped);
    return true;
}

/* the target of the hook jump at an export's entry (the rebuilt function, or the counting stub in front of it); NULL when
 * no hook was installed there */
void *HookTarget(uintptr_t original, const void *)
{
    for (const engine::DllHook &hook : kGuiEngineHooks) {
        const uint8_t *entry = reinterpret_cast<const uint8_t *>(original);
        if (hook.addr != original || entry[0] != 0xE9)
            continue;
        int32_t rel;
        memcpy(&rel, entry + 1, sizeof rel);
        return reinterpret_cast<void *>(original + 5 + rel);
    }
    return nullptr;
}

/* fills the jump of a redirected export with int3 too: only an import slot called it */
void WipeEntry(uintptr_t original, const void *context)
{
    if (!*static_cast<const bool *>(context))
        return;
    DWORD old = 0;
    if (!VirtualProtect(reinterpret_cast<void *>(original), 5, PAGE_EXECUTE_READWRITE, &old))
        return;
    memset(reinterpret_cast<void *>(original), 0xCC, 5);
    VirtualProtect(reinterpret_cast<void *>(original), 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(original), 5);
}

} /* namespace */

void CC_CDECL PaletteBlit_CopyRows(int32_t srcBase, int32_t srcStride, int32_t srcX, int32_t srcRow, int32_t width, int32_t height,
                                   int32_t dstBase, int32_t dstStride, int32_t dstX, int32_t dstRow, int32_t palette)
{
    engine::guiengine::blit::PaletteBlit::CopyRows(srcBase, srcStride, srcX, srcRow, width, height, dstBase, dstStride, dstX, dstRow, palette);
}

void S4R_InstallGuiEngineHooks()
{
    if (engine::InstallDllHooks("GuiEngine2.dll", 0x18800000, kGuiEngineHooks,
                                static_cast<unsigned>(sizeof kGuiEngineHooks / sizeof kGuiEngineHooks[0]))) {
        const bool wiped = WipeReplacedCode();
        /* the game's imports go to the rebuilt functions directly (in memory only) */
        unsigned total = 0;
        const unsigned redirected =
            engine::RedirectImports(nullptr, "GuiEngine2.dll", HookTarget, &wiped, WipeEntry, &total);
        S4R_Log("GuiEngine2 imports: %u of %u redirected in the game", redirected, total);
    }
}
