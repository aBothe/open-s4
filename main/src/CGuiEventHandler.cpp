/**
 * @file CGuiEventHandler.cpp
 * @brief CGuiEventHandler (vtable 0x602040): the deleting destructor (slot 1, 0x55F7F0), slot 0 (0x55F860, the GUI event
 *        dispatcher) and slot 2 (0x560930).
 */

/*
 * CGuiEventHandler.cpp - vtable slot 1 (0x55F7F0): push esi; mov esi, ecx; call the body 0x55F810; if bit 0 of the argument is
 * set, operator delete (0x5AFEF6) of the object; return the object (ret 4). Slot 2 (0x560930): xor eax, eax; ret (no argument,
 * returns 0). The body 0x55F810 is ResetFields below.
 *
 * Slot 0 (0x55F860, 1032 bytes, ret 8): stdcall with the object and the message on the stack. The listing reads both at
 * [esp+0x140], once before and once after its fourth register push. The EH frame only tracks the event objects, which have
 * no destructor, and is not reproduced.
 */
#include "game/BuildMenuDialog.hpp"
#include "game/states/CStateGame.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "CGuiEventHandler.hpp"
#include "CMenuItemList.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/script/ScriptNumberCommands.hpp"
#include "game/GuiTooltips.hpp"
#include "game/GuiRefreshMenuMessage.hpp"
#include "game/GuiRefreshInGameSave.hpp"
#include "game/states/dialogproc/GuiDialogMessageProcs.hpp"
#include "game/states/dialogproc/VehicleBarDialogProc.hpp"
#include "game/states/dialogproc/GraphicsMessageProc.hpp"
#include "game/states/dialogproc/SoundMessageProc.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/SidePanelSize.hpp"
#include "game/CGameClock.hpp"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "resources/CTextManager.hpp"
#include "util/Ftol.hpp"
#include "msvc6_crt.h"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace BuildMenuDialog = game::BuildMenuDialog;

/* 0x55F810 (thiscall, no arguments; ret 0): the body of the destructor. Every store of the listing is here; +8..+0x17 are left
 * as they are, as in the original. */
void CGuiEventHandler::ResetFields()
{
    panelFlag        = 0;
    reportPanel      = 0;
    lastProgressTick = 0;
    barBlinking      = 0;
    pad52            = 0;
    panelDialog      = engine::GuiDialog::None;
    subDialog        = engine::GuiDialog::None;
    sliderDialog     = engine::GuiDialog::None;
    dialog28         = engine::GuiDialog::None;
    noticeDialog     = engine::GuiDialog::None;
    dialog30         = engine::GuiDialog::None;
    dialog34         = engine::GuiDialog::None;
    menuDialog       = engine::GuiDialog::None;
    pad3c[0]         = engine::GuiDialog::None;
    pad3c[1]         = engine::GuiDialog::None;
    barDialog        = engine::GuiDialog::None;
    tooltipDialog    = engine::GuiDialog::None;
    waitDialog       = engine::GuiDialog::None;
    netGame          = 0;
}

/* 0x55F7A0 (thiscall, one stack argument: netGame; ret 4; returns this): the constructor. Its stores are those of ResetFields, and
 * +0x50 takes the argument instead of 0. */
CGuiEventHandler::CGuiEventHandler(uint8_t netGameFlag)
{
    ResetFields();
    netGame = netGameFlag;
}

/* 0x560930 (slot 2; thiscall, no arguments; ret 0): eax = 0 */
int32_t CGuiEventHandler::ReturnZero()
{
    return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------------
 * Slot 0 (0x55F860)
 * ------------------------------------------------------------------------------------------------------------------------- */
namespace {

/* the word at +0x12C of the object at 0xA32A04: picks one of two menu dialog sets (meaning not known) */
int32_t MenuSetWord() { return ::game::states::game::CStateGame::Current()->Options()->extendedTooltip; }

engine::IGuiEngine &Gui() { return *engine::IGuiEngine::Current(); }

constexpr engine::GuiDialog BAR_DIALOG = engine::GuiDialog::Dialog3B;
constexpr engine::GuiDialog TOOLTIP_DIALOG = engine::GuiDialog::Dialog39;
constexpr engine::GuiDialog NOTICE_DIALOG = engine::GuiDialog::Dialog48;
constexpr engine::GuiDialog WAIT_DIALOG = engine::GuiDialog::Dialog4A;

/* GuiEngine2 entry points of the game's dialogs, on the GUI engine (members of engine::IGuiEngine) */
void MoveDialog(engine::GuiDialog dialog, int x, int y)
{
    Gui().MoveDialog(dialog, x, y);
}
void GetDialogRect(engine::GuiDialog dialog, engine::Rectangle &rectangle)
{
    Gui().GetDialogRect(dialog, &rectangle);
}
void SetDlgToIgnore(engine::GuiDialog dialog, bool ignore)
{
    Gui().SetDlgToIgnore(dialog, ignore);
}
void SetSliderPosition(engine::GuiDialog dialog, int ctrl, int value)
{
    Gui().SetSliderPosition(dialog, ctrl, value);
}

void Send(uint32_t type)
{
    engine::CEvn_Event event(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}
void SendLogic(uint32_t type, uint32_t wParam)
{
    engine::CEvn_Logic event(type, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}
/* message 0x269 opens the menu; sent only when there is an event engine */
void RequestMenu()
{
    if (engine::IEventEngine::Current() != NULL)
        Send(engine::EvnEventType::kOpenMenu);
}

void PlayGuiSound(int sound) { S4R_GuiSound(sound); }

} /* namespace */

/* 0x560940 (thiscall, no arguments; ret 0): the slider dialog (+0x24) is checked; when it is set, control 0x25E of dialog 0 is
 * selected (SelectControl(0, 0x25E, true), as the listing pushes 1, 0x25E, 0 and the engine) */
void CGuiEventHandler::RefreshPanel()
{
    if (sliderDialog == engine::GuiDialog::None)
        return;
    Gui().SelectControl(engine::GuiDialog::Dialog00, ControlWord(GuiButton::MainBuildMenu), true);
}

/* 0x56D9A0 (cdecl, no arguments; ret 0): the counter at 0x66197C is decremented on every call (also when it stays above 0). When
 * it is 0 or less, the tooltip dialog 0x39 moves by +10 (flag 0xA30E2E set) or -10 (flag clear) in both axes, the flag toggles,
 * and the counter is set to 3. The rectangle is read before the counter. */
void CGuiEventHandler::ShakeTooltip()
{
    engine::Rectangle rect;
    GetDialogRect(TOOLTIP_DIALOG, rect);
    if (--TooltipShakeCounter() > 0)
        return;
    const int32_t left = rect.left;
    const int32_t top = rect.top;
    if (TooltipShakeFlag() != 0) {
        MoveDialog(TOOLTIP_DIALOG, left + 10, top + 10);
        TooltipShakeFlag() = 0;
    } else {
        MoveDialog(TOOLTIP_DIALOG, left - 10, top - 10);
        TooltipShakeFlag() = 1;
    }
    TooltipShakeCounter() = 3;
}

/* 0x563500 (cdecl, one stack argument: flags; ret 0). Bit 0 selects control 0x266 of dialog 0, bit 1 control 0x268, bit 2
 * control 0x267 and bit 3 control 0x269. The flags are stored at 0xA30C90. The original leaves the last SelectControl result in
 * eax; no caller reads it, so this is void. */
void CGuiEventHandler::SelectMenuButtons(uint32_t flags)
{
    Gui().SelectControl(engine::GuiDialog::Dialog00, ControlWord(GuiButton::MainShowBuildings), (flags & 1) != 0);
    Gui().SelectControl(engine::GuiDialog::Dialog00, ControlWord(GuiButton::MainShowWarriors), ((flags >> 1) & 1) != 0);
    Gui().SelectControl(engine::GuiDialog::Dialog00, ControlWord(GuiButton::MainShowSettlers), ((flags >> 2) & 1) != 0);
    Gui().SelectControl(engine::GuiDialog::Dialog00, ControlWord(GuiButton::MainShowSectorColors), ((flags >> 3) & 1) != 0);
    MenuButtonFlags() = flags;
}

namespace {

/* hides the rows in use, copies the rows into the menu list and sets the row count (CMenuItemList::SetRows, 0x562560) */
void SetMenuRows(int32_t count, const CMenuItemList::Row *rows)
{
    CMenuItemList::Instance().SetRows(count, rows);
}

/* the menu dialog (the id at +0x38 of the handler at 0xA32A30) */
engine::GuiDialog MenuDialog() { return CGuiEventHandler::Current()->menuDialog; }

} /* namespace */

/* 0x562AD0 (cdecl, no arguments; ret 0; mov al,1). Three rows (dialog, 0x3BE + k, 0x3C2 + k) are set, then Refresh at the scroll
 * position 0xA30C84, RenderGui, control 0x3C9 is shown and selected. The rows' item fields are not set (the original leaves stack garbage
 * there; WrapItem stores them). */
bool CGuiEventHandler::ShowMenuRows3()
{
    const engine::GuiDialog dialog = MenuDialog();
    const CMenuItemList::Row rows[3] = {{dialog, 0x3BE, 0x3C2, 0}, {dialog, 0x3BF, 0x3C3, 0}, {dialog, 0x3C0, 0x3C4, 0}};
    SetMenuRows(3, rows);
    CMenuItemList::Instance().Refresh(MenuScrollPosition());
    Gui().RenderGui();
    Gui().SetControlVisibility(dialog, 0x3C9, true);
    Gui().SelectControl(dialog, 0x3C9, true);
    return true;
}

/* 0x562B90 (cdecl, no arguments; ret 0; mov al,1). Control 0x3C9 gets the empty text and is hidden, RenderGui, four rows (controls
 * 0x3BE..0x3C5), then Refresh at the scroll position 0xA30C84. The rows' item fields are not set (see ShowMenuRows3). */
bool CGuiEventHandler::ShowMenuRows4()
{
    const engine::GuiDialog dialog = MenuDialog();
    Gui().SetText(dialog, 0x3C9, engine::IGuiEngine::EmptyText());
    Gui().SetControlVisibility(dialog, 0x3C9, false);
    Gui().RenderGui();
    const CMenuItemList::Row rows[4] = {
        {dialog, 0x3BE, 0x3C2, 0}, {dialog, 0x3BF, 0x3C3, 0}, {dialog, 0x3C0, 0x3C4, 0}, {dialog, 0x3C1, 0x3C5, 0}};
    SetMenuRows(4, rows);
    CMenuItemList::Instance().Refresh(MenuScrollPosition());
    return true;
}

/* 0x562C70 (cdecl, two stack arguments: the control and the flag; ret 0; no result). The font of the given control (0 when it is not
 * 0x3BE..0x3C1) is looked up in the four font words 0xA18284, 0xA18294, 0xA182A4 and 0xA182B4. Every control whose word equals it gets
 * the font 10 (flag set) or 9 (flag clear). */
void CGuiEventHandler::SetMenuFonts(uint32_t control, uint8_t large)
{
    const int32_t fonts[4] = {MenuRowFont(0), MenuRowFont(1), MenuRowFont(2), MenuRowFont(3)};
    const int32_t font = (large != 0) ? 10 : 9;
    int32_t wanted = 0;
    if (control - 0x3BE <= 3)
        wanted = fonts[control - 0x3BE];
    const engine::GuiDialog dialog = MenuDialog();
    for (int32_t k = 0; k < 4; ++k) {
        if (fonts[k] == wanted)
            Gui().SetFontTemplate(dialog, 0x3BE + k, font);
    }
}

/* 0x56D5F0 (cdecl, two stack arguments: the control and the flag byte; ret 0; no result): the font template of the control on the menu
   dialog. Template 13 when the flag is set; otherwise 11 for control 0x6AF and 14 for the other controls. Names are guesses. */
void CGuiEventHandler::SetMenuControlFont(int32_t control, uint8_t flag)
{
    const int32_t font = flag != 0 ? 13 : (control == 0x6AF ? 11 : 14);
    Gui().SetFontTemplate(MenuDialog(), control, font);
}

void CC_CDECL S4R_CGuiEventHandler_SetMenuControlFont(int32_t control, uint8_t flag)
{
    CGuiEventHandler::SetMenuControlFont(control, flag);
}

/* 0x56D530 (cdecl, no arguments; ret 0): see CGuiEventHandler.hpp. The listing reads the event engine (0xA32A10) only after the two
 * font calls; a null engine is passed on to SendAMessage as the original does. */
void CGuiEventHandler::SetMenuFontsAndSendEvent()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    Gui().SetFontTemplate(MenuDialog(), 0x6AF, 11);
    Gui().SetFontTemplate(MenuDialog(), 0x6B0, 14);
    /* the current handle goes into the extra word (the store after the pop of esi), as the inline constructor does it */
    engine::CEvn_Event event(0x276, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

void CC_CDECL S4R_CGuiEventHandler_SetMenuFontsAndSendEvent()
{
    CGuiEventHandler::SetMenuFontsAndSendEvent();
}

bool CC_CDECL S4R_CGuiEventHandler_ShowMenuRows3()
{
    return CGuiEventHandler::ShowMenuRows3();
}

bool CC_CDECL S4R_CGuiEventHandler_ShowMenuRows4()
{
    return CGuiEventHandler::ShowMenuRows4();
}

/* 0x562A00 (cdecl, no arguments; ret 0): see CGuiEventHandler.hpp. The rows are four Row records (dialog, ctrl, ctrlB) in the order of the
 * original; the item field is not written by the original, so it is 0 here. */
void CGuiEventHandler::ShowMenuEditRows()
{
    if (resources::CTextManager::Current() == nullptr) {
        return;
    }
    const engine::GuiDialog dialog = MenuDialog();
    Gui().SetControlVisibility(dialog, 0x3C9, false);
    const CMenuItemList::Row rows[4] = {
        {dialog, 0x3BE, 0x3C2, 0}, {dialog, 0x3BF, 0x3C3, 0}, {dialog, 0x3C0, 0x3C4, 0}, {dialog, 0x3C1, 0x3C5, 0}};
    SetMenuRows(4, rows);
    CMenuItemList::Instance().Refresh(0);
    Gui().SetEditProperties(dialog, 0x3C9, 0x60, engine::guiengine::EditFlags::AllChars);
}

void CC_CDECL S4R_CGuiEventHandler_ShowMenuEditRows()
{
    CGuiEventHandler::ShowMenuEditRows();
}

void CC_CDECL S4R_CGuiEventHandler_SetMenuFonts(uint32_t control, uint8_t large)
{
    CGuiEventHandler::SetMenuFonts(control, large);
}

namespace {

/* the two x87 chains of 0x55C990, each ending in _ftol */

// Origin (inferred): compiler-generated (same chain as S4R_CGuiEventHandler_UpdateWaitText (0x55C990, listed above))
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original 0x0055C990-0x0055CA6A (75 insns, too long to list; end from ret + padding)
/* the flag at 0xA18224 is set: start - tick * 0.071
 *   fild [start]; fild [tick]; fmul dword [0.071]; fsubp st(1), st; call _ftol */
int32_t CountdownTicks(int32_t start, int32_t tick)
{
    const float elapsed = static_cast<float>(static_cast<double>(tick) * game::script::kSecondsPerTick);
    return util::TruncateToInt(static_cast<float>(static_cast<double>(start) - elapsed));
}

// Origin (inferred): compiler-generated (same chain as S4R_CGuiEventHandler_UpdateWaitText (0x55C990, listed above))
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original 0x0055C990-0x0055CA6A (75 insns, too long to list; end from ret + padding)
/* the flag at 0xA18224 is clear: tick * 0.071
 *   fild [tick]; fmul dword [0.071]; call _ftol */
int32_t ScaledTicks(int32_t tick)
{
    return util::TruncateToInt(static_cast<float>(static_cast<double>(tick) * game::script::kSecondsPerTick));
}

} /* namespace */

/* 0x55C990 (cdecl, one stack argument: the tick; ret 0). The value is in seconds: the flag at 0xA18224 picks start - tick * 0.071
 * (start at 0xA18228, clamped at 0) or tick * 0.071. A value below 60 of the first kind is shown as "%d" with font template 2;
 * everything else as "hh:mm:ss" (hours = value / 3600, minutes = value / 60 % 60, seconds = value % 60; the original's magic
 * divisions give the truncating results). Text goes to control 0x8B of the wait dialog 0x4A. */
void CGuiEventHandler::UpdateWaitText(uint32_t tick)
{
    const int32_t t = static_cast<int32_t>(tick);
    int32_t value;
    if (WaitCountdownActive() != 0) {
        value = CountdownTicks(WaitCountdownStart(), t);
        if (value < 0)
            value = 0;
        if (value < 60) {
            Gui().SetFontTemplate(WAIT_DIALOG, 0x8B, 2);
            char text[0x32];
            crt_snprintf(text, sizeof text, "%d", value);
            Gui().SetText(WAIT_DIALOG, 0x8B, text);
            return;
        }
    } else {
        value = ScaledTicks(t);
    }
    char text[0x32];
    crt_snprintf(text, sizeof text, "%02u:%02u:%02u", static_cast<unsigned>(value / 3600),
                 static_cast<unsigned>((value / 60) % 60), static_cast<unsigned>(value % 60));
    Gui().SetText(WAIT_DIALOG, 0x8B, text);
}

/* 0x5691E0 (cdecl, no arguments; ret 0): a jmp to 0x5687D0, the body of the panel image (CLocalStatisticGraph::Draw) */
void CGuiEventHandler::DrawPanel4C() { game::statistics::CLocalStatisticGraph::Instance().Draw(); }
/* 0x56A950 (cdecl, no arguments; ret 0): a jmp to 0x569E20 */
void CGuiEventHandler::DrawPanel4B() { game::statistics::CPlayerStatisticGraph::Panel4B().Draw4B(); }
/* 0x56C130 (cdecl, no arguments; ret 0): a jmp to 0x56B600 */
void CGuiEventHandler::DrawPanel1C() { game::statistics::CPlayerStatisticGraph::Panel1C().Draw1C(); }

namespace {
/* closes a dialog that is open (id not -1) and sets its id to -1 */
void CloseIfOpen(engine::GuiDialog &dialog)
{
    if (dialog != engine::GuiDialog::None) {
        Gui().CloseDialog(dialog);
        dialog = engine::GuiDialog::None;
    }
}
} /* namespace */

/* 0x5634D0 (cdecl, no arguments; ret 0): CloseIfOpen of dialog28 (+0x28) of the handler at 0xA32A30. The original's eax (the
 * CloseDialog result, or -1 when the dialog was not open) is not read by its callers (the message handler's switch). */
void CGuiEventHandler::CloseDialog28()
{
    CloseIfOpen(Current()->dialog28);
}

/* 0x5634D0: thunk to CGuiEventHandler::CloseDialog28 (cdecl, plain ret) */
void CC_CDECL S4R_CGuiEventHandler_CloseDialog28()
{
    CGuiEventHandler::CloseDialog28();
    S4R_NO_TAIL_JUMP();
}

/* 0x561270 (thiscall, no arguments; ret 0). Closes the open dialogs in this order: +0x44, +0x20, +0x1C (the id becomes 0, not -1),
 * +0x2C, +0x28, +0x24, then +0x30 (first command 0x1E2 is sent as a CEvn_Logic with player 0, and reportPanel is cleared),
 * +0x34, +0x38, +0x3C, +0x40, +0x48, +0x4C. The original's EH frame (fs:[0]) only guards the local event, whose destructor is
 * trivial, and runs only while unwinding: it is not reproduced. */
void CGuiEventHandler::ReleasePanel()
{
    CloseIfOpen(barDialog);
    CloseIfOpen(subDialog);
    if (panelDialog != engine::GuiDialog::None) {
        Gui().CloseDialog(panelDialog);
        panelDialog = engine::GuiDialog::Dialog00;
    }
    CloseIfOpen(noticeDialog);
    CloseIfOpen(dialog28);
    CloseIfOpen(sliderDialog);
    if (dialog30 != engine::GuiDialog::None) {
        engine::CEvn_Logic command(0x1E2, 0, 0);
        engine::IEventEngine::Current()->SendAMessage(command);
        reportPanel = 0;
        Gui().CloseDialog(dialog30);
        dialog30 = engine::GuiDialog::None;
    }
    CloseIfOpen(dialog34);
    CloseIfOpen(menuDialog);
    CloseIfOpen(pad3c[0]);
    CloseIfOpen(pad3c[1]);
    CloseIfOpen(tooltipDialog);
    CloseIfOpen(waitDialog);
    s_showPerformanceDisplay = false; /* rebuild only */
}

/* 0x561430 (thiscall, one stack argument: a byte flag; ret 4; no caller reads eax). Lays the dialogs out for the screen size. With
 * flag 0 and an open menu, the menu is reopened first (messages 0x26A, 0x269, 0x1773). Dialog 1 is open above a height of 600 (with
 * command 0x1E2), dialog 2 above 768. Then the open dialogs are moved. The original's EH frame only guards the local events (trivial
 * destructors) and is not reproduced. */
void CGuiEventHandler::Redraw(uint8_t flag)
{
    if (flag == 0 && menuDialog != engine::GuiDialog::None && engine::IEventEngine::Current() != NULL) {
        Send(engine::EvnEventType::kMenuToBar);
        Send(engine::EvnEventType::kOpenMenu);
        Send(engine::EvnEventType::kMessageRefresh);
    }
    const int32_t height = screen[3]; /* read after the messages; the later uses of the menu and bar dialogs take this value */
    if (height <= 600) {
        if (dialog30 != engine::GuiDialog::None) {
            SendLogic(0x1E2, 0);
            reportPanel = 0;
            Gui().CloseDialog(dialog30);
            dialog30 = engine::GuiDialog::None;
        }
        CloseIfOpen(dialog34);
    } else {
        if (dialog30 == engine::GuiDialog::None) {
            Gui().OpenDialog(engine::GuiDialog::Dialog01, S4R_DialogProc_55F170);
            dialog30 = engine::GuiDialog::Dialog01;
            SendLogic(0x1E2, 1);
            reportPanel = 1;
        }
        if (height <= 768) {
            CloseIfOpen(dialog34);
        } else if (dialog34 == engine::GuiDialog::None) {
            Gui().OpenDialog(engine::GuiDialog::Dialog02, S4R_Camera_MessageProc);
            dialog34 = engine::GuiDialog::Dialog02;
        }
    }

    engine::Rectangle rect;
    /* the camera dialog is the lowest part of the side panel: the map may take the whole width where it ends */
    if (dialog34 != engine::GuiDialog::None) {
        GetDialogRect(dialog34, rect);
        engine::gfxengine::SidePanelSize::Instance().height = rect.bottom + 1;
    }
    if (noticeDialog != engine::GuiDialog::None) {
        GetDialogRect(NOTICE_DIALOG, rect);
        const int32_t half = rect.Width() / 2;
        MoveDialog(NOTICE_DIALOG, (screen[2] - 0xD2) / 2 - half + 0xD2, 10);
    }
    if (waitDialog != engine::GuiDialog::None) {
        GetDialogRect(WAIT_DIALOG, rect);
        MoveDialog(WAIT_DIALOG, screen[2] - rect.Width(), 0);
    }
    if (menuDialog != engine::GuiDialog::None) {
        GetDialogRect(menuDialog, rect);
        MoveDialog(menuDialog, 0xD1, height - rect.Height());
    } else if (barDialog != engine::GuiDialog::None) {
        GetDialogRect(BAR_DIALOG, rect);
        MoveDialog(BAR_DIALOG, 0xD1, height - rect.Height());
    }
    if (MenuSetWord() != 0) {
        GetDialogRect(engine::GuiDialog::Dialog49, rect);
        const int32_t y = screen[3] - rect.Height();
        const int32_t x = screen[2] - rect.Width();
        MoveDialog(engine::GuiDialog::Dialog49, x, y);
    }
}

void CC_THISCALL S4R_CGuiEventHandler_Redraw(CGuiEventHandler *self, uint8_t flag)
{
    self->Redraw(flag);
    S4R_NO_TAIL_JUMP();
}

uint8_t CGuiEventHandler::Call562110(const engine::CEvn_Event &m) { return S4R_CGuiEventHandler_HandleMenuMessage(this, &m); }
/* 0x560C70: the info panel. A null record (lParam) changes nothing. Otherwise the open panel dialog is closed (-1 when none) and
 * the record's key dword +0 picks the dialog to open (keys 0..5; other keys open nothing). The id is stored in panelDialog. */
void CGuiEventHandler::ReplacePanel(const engine::CEvn_Event &message)
{
    const uint32_t *record = reinterpret_cast<const uint32_t *>(message.lParam);
    if (record == nullptr)
        return;
    if (panelDialog != engine::GuiDialog::None) {
        Gui().CloseDialog(panelDialog);
        panelDialog = engine::GuiDialog::None;
    }
    switch (record[0]) {
    case 0: Gui().OpenDialog(engine::GuiDialog::Dialog24, S4R_Graphics_MessageProc); panelDialog = engine::GuiDialog::Dialog24; break;
    case 1: Gui().OpenDialog(engine::GuiDialog::Dialog25, S4R_Sound_MessageProc); panelDialog = engine::GuiDialog::Dialog25; break;
    case 2: Gui().OpenDialog(engine::GuiDialog::Dialog26, S4R_GameSettings_MessageProc); panelDialog = engine::GuiDialog::Dialog26; break;
    case 3: Gui().OpenDialog(engine::GuiDialog::Dialog27, S4R_MessageFilter_MessageProc); panelDialog = engine::GuiDialog::Dialog27; break;
    case 4: Gui().OpenDialog(engine::GuiDialog::Dialog3A, S4R_Chat_MessageProc); panelDialog = engine::GuiDialog::Dialog3A; break;
    case 5: Gui().OpenDialog(engine::GuiDialog::Dialog21, S4R_InGameSaveDialog_MessageProc); panelDialog = engine::GuiDialog::Dialog21; break;
    default: break;
    }
}

/* 0x560AA0: the sub panel. Same shape as ReplacePanel with subDialog and the key in dword +4: 0x0B..0x1B open the dialogs 0x2E..0x38,
 * the keys 0x12..0x18 and the others open nothing (the dialog is still closed first). A null record changes nothing. */
void CGuiEventHandler::ReplaceSubPanel(const engine::CEvn_Event &message)
{
    const uint32_t *record = reinterpret_cast<const uint32_t *>(message.lParam);
    if (record == nullptr)
        return;
    if (subDialog != engine::GuiDialog::None) {
        Gui().CloseDialog(subDialog);
        subDialog = engine::GuiDialog::None;
    }
    switch (record[1]) {
    case 0x0B: Gui().OpenDialog(engine::GuiDialog::Dialog2E, S4R_WeaponProduction_MessageProc); subDialog = engine::GuiDialog::Dialog2E; break;
    case 0x0C: Gui().OpenDialog(engine::GuiDialog::Dialog2F, S4R_ToolProduction_MessageProc); subDialog = engine::GuiDialog::Dialog2F; break;
    case 0x0D: Gui().OpenDialog(engine::GuiDialog::Dialog36, S4R_TradeCargo_MessageProc); subDialog = engine::GuiDialog::Dialog36; break;
    case 0x0E: Gui().OpenDialog(engine::GuiDialog::Dialog35, S4R_TradeGoods_MessageProc); subDialog = engine::GuiDialog::Dialog35; break;
    case 0x0F: Gui().OpenDialog(engine::GuiDialog::Dialog32, S4R_StorageGoods_MessageProc); subDialog = engine::GuiDialog::Dialog32; break;
    case 0x10: Gui().OpenDialog(engine::GuiDialog::Dialog30, S4R_BarracksProduction_MessageProc); subDialog = engine::GuiDialog::Dialog30; break;
    case 0x11: Gui().OpenDialog(engine::GuiDialog::Dialog33, S4R_VehicleBarDialogProc); subDialog = engine::GuiDialog::Dialog33; break;
    case 0x19: Gui().OpenDialog(engine::GuiDialog::Dialog37, S4R_SidebarGroups_MessageProc); subDialog = engine::GuiDialog::Dialog37; break;
    case 0x1A: Gui().OpenDialog(engine::GuiDialog::Dialog38, S4R_Magic_MessageProc); subDialog = engine::GuiDialog::Dialog38; break;
    case 0x1B: Gui().OpenDialog(engine::GuiDialog::Dialog34, S4R_EyeCatcher_MessageProc); subDialog = engine::GuiDialog::Dialog34; break;
    default: break;
    }
}

/* the hook entry points (thiscall, the message as one stack argument) */
void CC_THISCALL S4R_CGuiEventHandler_ReplacePanel(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    self->ReplacePanel(*message);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGuiEventHandler_ReplaceSubPanel(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    self->ReplaceSubPanel(*message);
    S4R_NO_TAIL_JUMP();
}

uint8_t CGuiEventHandler::OnTick()
{
    if (engine::IGfxEngine::Current() == NULL)
        return 0;
    if (netGame != 0 && tooltipDialog == TOOLTIP_DIALOG)
        ShakeTooltip();
    if (waitDialog != engine::GuiDialog::None) {
        uint32_t tick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
        if (tick - lastProgressTick >= 0x0E) {
            UpdateWaitText(tick);
            lastProgressTick = tick;
        }
    }
    if (barDialog == engine::GuiDialog::None || barBlinking == 0)
        return 0;
    if (--BarBlinkCounter() > 0)
        return 0;
    if (BarBlinkFlag() != 0) {
        Gui().SetImages(BAR_DIALOG, ControlWord(GuiButton::MessagesToggle), 0x148, 0x149);
        BarBlinkFlag() = 0;
    } else {
        Gui().SetImages(BAR_DIALOG, ControlWord(GuiButton::MessagesToggle), 0x14A, 0x14B);
        BarBlinkFlag() = 1;
    }
    BarBlinkCounter() = 5;
    return 0;
}

uint8_t CGuiEventHandler::OnPanelClosed()
{
    sliderDialog = engine::GuiDialog::Dialog00;
    Gui().OpenDialog(BuildMenuDialog::Basic, S4R_BuildBasic_MessageProc);
    panelDialog = engine::GuiDialog::None;
    if (netGame != 0)
        SetDlgToIgnore(engine::GuiDialog::Dialog24, true);
    RefreshPanel();
    if (reportPanel != 0)
        SendLogic(0x1E2, 1);
    if (barDialog != engine::GuiDialog::None)
        return 0;
    Gui().OpenDialog(BAR_DIALOG, &S4R_BarDialog_MessageProc);
    barDialog = BAR_DIALOG;
    Redraw(1);
    return 0;
}

uint8_t CGuiEventHandler::ResetPanelButtons()
{
    if (subDialog != engine::GuiDialog::None) {
        if (subDialog == engine::GuiDialog::Dialog34) {
            Gui().ResetRadioGroup(engine::GuiDialog::Dialog34, ControlWord(GuiButton::EyeCatcherCoatOfArms));
            SendLogic(0x1CC, 0);
            Send(engine::EvnEventType::kCloseSubDialog);
        }
        if (subDialog == engine::GuiDialog::Dialog38) {
            Gui().ResetRadioGroup(engine::GuiDialog::Dialog38, ControlWord(GuiButton::MagicGodlyGift));
            return 0;
        }
    }
    switch (panelDialog) {
    case BuildMenuDialog::Basic: Gui().ResetRadioGroup(BuildMenuDialog::Basic, ControlWord(GuiButton::BuildBasicForestersHut)); break;
    case BuildMenuDialog::Metal: Gui().ResetRadioGroup(BuildMenuDialog::Metal, ControlWord(GuiButton::BuildMetalWeaponsmithsWorks)); break;
    case BuildMenuDialog::Food: Gui().ResetRadioGroup(BuildMenuDialog::Food, ControlWord(GuiButton::BuildFoodFishermansHut)); break;
    case BuildMenuDialog::Transport: Gui().ResetRadioGroup(BuildMenuDialog::Transport, ControlWord(GuiButton::BuildTransportStorageArea)); break;
    case BuildMenuDialog::Military: Gui().ResetRadioGroup(BuildMenuDialog::Military, ControlWord(GuiButton::BuildMilitarySmallTower)); break;
    default:  break;
    }
    return 1;
}

/* 0x554500 (cdecl, one stack argument; ret 0; mov al,1 on both paths): the text of the notice dialog. CTextManager's slot 1
 * gives the text of 0x7AC when the argument is 1, else of 0x78E; it is set as control 0x703 of dialog 0x48. The object is the
 * text manager, not this. Returns true. */
bool CGuiEventHandler::SetNoticeText(uint32_t which)
{
    const int textId = (which == 1) ? 0x7AC : 0x78E;
    const char *text = resources::CTextManager::Current()->GetText(textId);
    Gui().SetText(NOTICE_DIALOG, 0x703, text);
    return true;
}

namespace {

/* the menu item list (CMenuItemList, 0xA18278): the refresh shows the last item, the one at count - 1 */
void MenuLast()
{
    CMenuItemList &menu = CMenuItemList::Instance();
    menu.Refresh(menu.count - 1);
}

} /* namespace */

/* 0x562920 (cdecl, one stack argument: the message; ret 0; no caller reads eax). Messages 0x264 and 0x265 add the pair (lParam,
 * wParam) and then call MenuLast. 0x266 calls 0x5624C0 with wParam. 0x267, 0x268, 0x279 and 0x27A call CMenuItemList::Reset, then, when
 * wParam is not null, add one pair per unit of the low word of lParam from the array at wParam (pair[1] first, then pair[0]),
 * then MenuLast. Other types do nothing. The original's dispatch is a jump table: type - 0x264 indexes a byte table at 0x5629E0. */
void CGuiEventHandler::MenuMessage(const engine::CEvn_Event *message)
{
    if (message == NULL)
        return;
    const uint32_t lParam = message->lParam;
    const uint32_t wParam = message->wParam;
    switch (message->type) {
    case engine::EvnEventType::kMenuAddItem:
    case engine::EvnEventType::kMenuAddItemQuiet:
        CMenuItemList::Instance().Add(lParam, reinterpret_cast<const char *>(wParam));
        MenuLast();
        return;
    case engine::EvnEventType::kMenuRemoveItem:
        CMenuItemList::Instance().RemoveAt(static_cast<int32_t>(wParam));
        return;
    case engine::EvnEventType::kMessageLineRefresh:
    case engine::EvnEventType::kMessageLinePopup:
    case 0x279:
    case 0x27A: {
        CMenuItemList::Instance().Reset();
        const uint32_t *pair = reinterpret_cast<const uint32_t *>(wParam);
        if (pair == NULL)
            return;
        for (uint32_t i = 0; i < (lParam & 0xFFFF); ++i, pair += 2)
            CMenuItemList::Instance().Add(pair[1], reinterpret_cast<const char *>(pair[0]));
        MenuLast();
        return;
    }
    default:
        return;
    }
}

uint8_t CGuiEventHandler::ShowNotice(const engine::CEvn_Event &message)
{
    if (noticeDialog != engine::GuiDialog::None)
        return 1;
    Gui().OpenDialog(NOTICE_DIALOG, S4R_DialogProc_554560);
    noticeDialog = NOTICE_DIALOG;
    engine::Rectangle rect;
    GetDialogRect(NOTICE_DIALOG, rect);
    int32_t width = rect.Width();
    MoveDialog(NOTICE_DIALOG, (screen[2] - 0xD2) / 2 - width / 2 + 0xD2, 0x0A);
    SetNoticeText(message.wParam);
    return 1;
}

uint8_t CGuiEventHandler::ShowMenuDialog(engine::GuiDialog dialog, bool network)
{
    menuDialog = dialog;
    Gui().OpenDialog(dialog, network ? S4R_NetworkMenuDialog_MessageProc : S4R_MenuDialog_MessageProc);
    if (!network)
        Send(engine::EvnEventType::kMessageRefresh);
    Redraw(1);
    return 1;
}

uint8_t CGuiEventHandler::ShowMenu()
{
    if (barDialog != engine::GuiDialog::None) {
        Gui().CloseDialog(BAR_DIALOG);
        barDialog = engine::GuiDialog::None;
        barBlinking = 0;
    }
    if (menuDialog != engine::GuiDialog::None)
        return 1;
    /* one dialog per screen width, per menu set and per kind of game */
    const bool network = netGame != 0;
    const bool second = MenuSetWord() != 0;
    if (screen[2] >= 0x500)
        return ShowMenuDialog(second ? (network ? engine::GuiDialog::Dialog46 : engine::GuiDialog::Dialog40) : (network ? engine::GuiDialog::Dialog47 : engine::GuiDialog::Dialog41), network);
    if (screen[2] >= 0x400)
        return ShowMenuDialog(second ? (network ? engine::GuiDialog::Dialog44 : engine::GuiDialog::Dialog3E) : (network ? engine::GuiDialog::Dialog45 : engine::GuiDialog::Dialog3F), network);
    return ShowMenuDialog(second ? (network ? engine::GuiDialog::Dialog42 : engine::GuiDialog::Dialog3C) : (network ? engine::GuiDialog::Dialog43 : engine::GuiDialog::Dialog3D), network);
}

uint8_t CGuiEventHandler::SetMenuText(const engine::CEvn_Event &message)
{
    if (menuDialog == engine::GuiDialog::None)
        RequestMenu();
    PlayGuiSound(1);
    int ctrl = message.lParam == 0 ? 0x6AF : 0x6B0;
    const char *text = resources::CTextManager::Current()->GetText(static_cast<int>(message.wParam));
    Gui().SetText(menuDialog, ctrl, text);
    return 1;
}

/* the sound, then MenuMessage (0x562920) */
uint8_t CGuiEventHandler::LeaveMenu(const engine::CEvn_Event &message)
{
    PlayGuiSound(1);
    MenuMessage(&message);
    return 1;
}

uint8_t CGuiEventHandler::OnBarClick(const engine::CEvn_Event &message)
{
    if (netGame != 0)
        return 0;
    if (menuDialog != engine::GuiDialog::None)
        return LeaveMenu(message);
    if (barDialog != engine::GuiDialog::None)
        return 1;
    PlayGuiSound(4);
    Gui().OpenDialog(BAR_DIALOG, &S4R_BarDialog_MessageProc);
    barDialog = BAR_DIALOG;
    Redraw(1);
    return 1;
}

uint8_t CGuiEventHandler::OnKey(const engine::CEvn_Event &message)
{
    const bool plain = message.type == engine::EvnEventType::kMessageLinePopup || message.type == 0x279;
    if (plain) {
        if (netGame != 0)
            return 0;
        if (menuDialog == engine::GuiDialog::None) {
            RequestMenu();
            return 0;
        }
        if (message.type != 0x279)
            PlayGuiSound(5);
    }
    if ((message.lParam & 0xFFFF) != 0)
        barBlinking = 1;
    if (netGame != 0)
        return 0;
    if (!plain && (message.lParam & 0xFFFF0000u) != 0 && message.type != 0x27A)
        PlayGuiSound(4);
    if (menuDialog == engine::GuiDialog::None)
        return 1;
    return LeaveMenu(message);
}

uint8_t CGuiEventHandler::OnTooltip(const engine::CEvn_Event &message)
{
    if (netGame == 0)
        return 1;
    if (message.lParam == 1) {
        if (tooltipDialog == engine::GuiDialog::None) {
            Gui().OpenDialog(TOOLTIP_DIALOG, &CGuiEventHandler::TooltipDialogProc);
            tooltipDialog = TOOLTIP_DIALOG;
        }
        MoveDialog(TOOLTIP_DIALOG, static_cast<int32_t>(message.wParam >> 16), static_cast<uint16_t>(message.wParam));
        return 1;
    }
    if (tooltipDialog != TOOLTIP_DIALOG)
        return 1;
    Gui().CloseDialog(TOOLTIP_DIALOG);
    tooltipDialog = engine::GuiDialog::None;
    return 1;
}

uint8_t CC_STDCALL CGuiEventHandler::HandleEvent(engine::CEvn_Event &message)
{
    switch (message.type) {
    case engine::EvnEventType::kTick: return OnTick();
    case 0x0D: return OnShortcut(message);
    case 0x0B: return Call562110(message);
    case engine::EvnEventType::kPanelClosed: return OnPanelClosed();
    case engine::EvnEventType::kSelectionReset: return ResetPanelButtons();
    case engine::EvnEventType::kInfoPanelOpen:
        panelFlag = 0;
        OpenTypePanel(message);
        return 1;
    case engine::EvnEventType::kSelectionCleared:
        panelFlag = 0;
        RefreshPanel();
        return 1;
    case engine::EvnEventType::kInfoPanelRefresh:
        if (panelDialog != engine::GuiDialog::None)
            RefreshTypePanel(message);
        return 1;
    case engine::EvnEventType::kZoom:
        if (sliderDialog != engine::GuiDialog::None)
            SetSliderPosition(sliderDialog, 0x265, static_cast<int>(message.lParam));
        return 1;
    case engine::EvnEventType::kInfoSubPanelRefresh:
        if (subDialog != engine::GuiDialog::None)
            RefreshTypePanel(message);
        return 1;
    case engine::EvnEventType::kInfoSubPanelOpen:
        ReplaceSubPanel(message);
        return 1;
    case engine::EvnEventType::kCloseSubDialog:
        if (subDialog != engine::GuiDialog::None) {
            Gui().CloseDialog(subDialog);
            subDialog = engine::GuiDialog::None;
        }
        return 1;
    case engine::EvnEventType::kShowNotice: return ShowNotice(message);
    case engine::EvnEventType::kSetMenuText: return SetMenuText(message);
    case engine::EvnEventType::kMenuAddItem:
        if (netGame != 0)
            return 0;
        if (menuDialog == engine::GuiDialog::None) {
            RequestMenu();
            return 0;
        }
        PlayGuiSound(5);
        return OnBarClick(message);
    case engine::EvnEventType::kMenuAddItemQuiet: return OnBarClick(message);
    case engine::EvnEventType::kMenuRemoveItem:
        if (netGame != 0 || menuDialog == engine::GuiDialog::None)
            return 0;
        return LeaveMenu(message);
    case engine::EvnEventType::kMessageLineRefresh:
    case engine::EvnEventType::kMessageLinePopup:
    case 0x279:
    case 0x27A: return OnKey(message);
    case engine::EvnEventType::kOpenMenu: return ShowMenu();
    case engine::EvnEventType::kMenuToBar:
        if (menuDialog != engine::GuiDialog::None) {
            Gui().CloseDialog(menuDialog);
            menuDialog = engine::GuiDialog::None;
            Gui().OpenDialog(BAR_DIALOG, &S4R_BarDialog_MessageProc);
            barDialog = BAR_DIALOG;
            Gui().SetImages(BAR_DIALOG, ControlWord(GuiButton::MessagesToggle), 0x148, 0x149);
            Redraw(1);
            barBlinking = 0;
        }
        return 1;
    case engine::EvnEventType::kPanelOpen:
        if (panelFlag != 0 && panelDialog != engine::GuiDialog::None)
            RefreshInfoPanel(message);
        return 1;
    case engine::EvnEventType::kPanelRefresh:
        panelFlag = 1;
        ReplacePanel(message);
        return 1;
    case engine::EvnEventType::kReleasePanel:
        ReleasePanel();
        return 1;
    case engine::EvnEventType::kTooltip: return OnTooltip(message);
    case engine::EvnEventType::kSelectMenuButtons:
        if (sliderDialog != engine::GuiDialog::None)
            SelectMenuButtons(message.wParam);
        return 1;
    case engine::EvnEventType::kScreenRect: {
        /* wParam points to the rectangle; the message is read again for each word, as in the original */
        for (int i = 0; i < 4; ++i)
            screen[i] = reinterpret_cast<const int32_t *>(message.wParam)[i];
        Redraw(0);
        return 1;
    }
    case engine::EvnEventType::kWaitOpen:
        if (waitDialog == engine::GuiDialog::None) {
            Gui().OpenDialog(WAIT_DIALOG, &CGuiEventHandler::WaitDialogProc);
            waitDialog = WAIT_DIALOG;
            Redraw(1);
        }
        return 1;
    case engine::EvnEventType::kWaitClose:
        s_showPerformanceDisplay = false; /* rebuild only */
        if (waitDialog != engine::GuiDialog::None) {
            Gui().CloseDialog(WAIT_DIALOG);
            waitDialog = engine::GuiDialog::None;
        }
        return 1;
    case engine::EvnEventType::kStatisticsUpdate:
        if (panelDialog == engine::GuiDialog::Dialog1C)
            DrawPanel1C();
        else if (panelDialog == engine::GuiDialog::Dialog4B)
            DrawPanel4B();
        else if (panelDialog == engine::GuiDialog::Dialog4C)
            DrawPanel4C();
        return 0;
    case 0x278:
        Gui().SelectControl(engine::GuiDialog::Dialog04, ControlWord(GuiButton::SettlersTabFindSettler), true);
        return 1;
    default: return 0;
    }
}

/* 0x56DA60 (GuiDialogProc of the tooltip dialog 0x39; see CGuiEventHandler.hpp): the event engine is checked first. */
bool CGuiEventHandler::TooltipDialogProc(int32_t event, int32_t ctrl, int32_t param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case 0:
        TooltipShakeFlag() = 0;
        break;
    case 8:
        SetTooltipText(param, false);
        break;
    case 9:
        SetTooltipText(param, true);
        break;
    default:
        break;
    }
    return true;
}

bool CGuiEventHandler::ShowsPerformanceDisplay()
{
    const CGuiEventHandler *handler = Current();
    return s_showPerformanceDisplay && handler != nullptr && handler->waitDialog != engine::GuiDialog::None && WaitCountdownActive() == 0;
}

/* 0x55CA70 (GuiDialogProc of the wait dialog 0x4A; see CGuiEventHandler.hpp): the event engine is checked first. */
bool CGuiEventHandler::WaitDialogProc(int32_t event, int32_t ctrl, int32_t param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case 0:
        WaitCountdownStart() = 0;
        WaitCountdownActive() = 0;
        Gui().SetFontTemplate(WAIT_DIALOG, 0x8B, 7);
        break;
    case 8:
        Gui().SetTooltip(engine::IGuiEngine::EmptyText());
        break;
    case 9:
        Gui().SetTooltipExt(engine::IGuiEngine::EmptyText());
        break;
    default:
        break;
    }
    return true;
}

/* the cdecl hook thunks of the two dialog procedures (three arguments; the bool is returned in al) */
bool CC_CDECL S4R_CGuiEventHandler_TooltipDialogProc(int32_t event, int32_t ctrl, int32_t param)
{
    const bool result = CGuiEventHandler::TooltipDialogProc(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_CGuiEventHandler_WaitDialogProc(int32_t event, int32_t ctrl, int32_t param)
{
    const bool result = CGuiEventHandler::WaitDialogProc(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the stdcall hook thunk (two arguments, ret 8) */
uint8_t CC_STDCALL S4R_CGuiEventHandler_HandleEvent(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    uint8_t result = self->CGuiEventHandler::HandleEvent(*const_cast<engine::CEvn_Event *>(message));
    S4R_NO_TAIL_JUMP();
    return result;
}

CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_DeletingDestructor(CGuiEventHandler *self, uint32_t flags)
{
    self->CGuiEventHandler::~CGuiEventHandler();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

int32_t CC_THISCALL S4R_CGuiEventHandler_Slot2(CGuiEventHandler *self)
{
    int32_t result = self->CGuiEventHandler::ReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CGuiEventHandler_RefreshPanel(CGuiEventHandler *self)
{
    self->RefreshPanel();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_DrawPanel4C()
{
    CGuiEventHandler::DrawPanel4C();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_DrawPanel4B()
{
    CGuiEventHandler::DrawPanel4B();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_DrawPanel1C()
{
    CGuiEventHandler::DrawPanel1C();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGuiEventHandler_ResetFields(CGuiEventHandler *self)
{
    self->ResetFields();
    S4R_NO_TAIL_JUMP();
}

bool CC_CDECL S4R_CGuiEventHandler_SetNoticeText(uint32_t which)
{
    const bool result = CGuiEventHandler::SetNoticeText(which);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CGuiEventHandler_ReleasePanel(CGuiEventHandler *self)
{
    self->ReleasePanel();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_ShakeTooltip()
{
    CGuiEventHandler::ShakeTooltip();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_SelectMenuButtons(uint32_t flags)
{
    CGuiEventHandler::SelectMenuButtons(flags);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_UpdateWaitText(uint32_t tick)
{
    CGuiEventHandler::UpdateWaitText(tick);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGuiEventHandler_MenuMessage(const engine::CEvn_Event *message)
{
    CGuiEventHandler::MenuMessage(message);
    S4R_NO_TAIL_JUMP();
}

CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_Construct(CGuiEventHandler *self, uint8_t netGameFlag)
{
    CGuiEventHandler *const result = ::new (self) CGuiEventHandler(netGameFlag);
    S4R_NO_TAIL_JUMP();
    return result;
}
