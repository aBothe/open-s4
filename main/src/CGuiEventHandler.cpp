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
#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "CMenuItemList.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/GuiTooltips.hpp"
#include "game/GuiRefreshMenuMessage.hpp"
#include "game/GuiRefreshInGameSave.hpp"
#include "game/states/GuiDialogMessageProcs.hpp"
#include "game/VehicleBarDialogProc.hpp"
#include "game/PanelDialog24MessageProc.hpp"
#include "game/SoundDialog25MessageProc.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/SidePanelSize.hpp"
#include "game/CGameClock.hpp"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "resources/CTextManager.hpp"
#include "util/Ftol.hpp"
#include "msvc6_crt.h"

namespace {

/* the globals of the menu rows and the wait countdown. Names are by use (no string or RTTI names them): */
/* the flags of the last SelectMenuButtons call (0xA30C90, written only there in the rebuilt code) */
inline uint32_t &MenuButtonFlags() { return GAME_VAR(uint32_t, 0x00A30C90); }
/* the scroll position given to CMenuItemList::Refresh by the row functions (0xA30C84) */
inline int32_t &MenuScrollPosition() { return GAME_VAR(int32_t, 0x00A30C84); }
/* the font word of menu row k, controls 0x3BE + k (0xA18284, 0xA18294, 0xA182A4, 0xA182B4) */
inline int32_t &MenuRowFont(unsigned k) { return GAME_VAR(int32_t, 0x00A18284 + 0x10 * k); }
/* the wait dialog's countdown: non-zero picks the countdown from the start tick (guess: a flag) (0xA18224) */
inline uint8_t &WaitCountdownActive() { return GAME_VAR(uint8_t, 0x00A18224); }
/* the countdown's start value in seconds (0xA18228) */
inline int32_t &WaitCountdownStart() { return GAME_VAR(int32_t, 0x00A18228); }

} /* namespace */

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* 0x55F810 (thiscall, no arguments; ret 0): the body of the destructor: stores the vtable 0x602040 and clears the fields.
 * Every store of the listing is here; +8..+0x17 are left as they are, as in the original. */
void CGuiEventHandler::ResetFields()
{
    vptr             = (const void *)0x00602040;
    panelFlag        = 0;
    reportPanel      = 0;
    lastProgressTick = 0;
    barBlinking      = 0;
    pad52            = 0;
    panelDialog      = -1;
    subDialog        = -1;
    sliderDialog     = -1;
    dialog28         = -1;
    noticeDialog     = -1;
    dialog30         = -1;
    dialog34         = -1;
    menuDialog       = -1;
    pad3c[0]         = -1;
    pad3c[1]         = -1;
    barDialog        = -1;
    tooltipDialog    = -1;
    waitDialog       = -1;
    netGame          = 0;
}

/* 0x55F7A0 (thiscall, one stack argument: netGame; ret 4; returns this): the constructor. Its stores are those of ResetFields, and
 * +0x50 takes the argument instead of 0. */
CGuiEventHandler *CGuiEventHandler::Construct(uint8_t netGameFlag)
{
    ResetFields();
    netGame = netGameFlag;
    return this;
}

/* 0x55F7F0 (vtable slot 1; thiscall, one argument: flags; ret 4) */
CGuiEventHandler *CGuiEventHandler::DeletingDestructor(uint32_t flags)
{
    ResetFields();
    if ((flags & 1) != 0)
        OPERATOR_DELETE(this);
    return this;
}

/* 0x560930 (vtable slot 2; thiscall, no arguments; ret 0): eax = 0 */
int32_t CGuiEventHandler::Slot2()
{
    return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------------
 * Slot 0 (0x55F860)
 * ------------------------------------------------------------------------------------------------------------------------- */
namespace {

/* the word at +0x12C of the object at 0xA32A04: picks one of two menu dialog sets (meaning not known) */
int32_t MenuSetWord() { return *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(&game::CGameClock::Instance()) + 0x12C); }

engine::IGuiEngine &Gui() { return *engine::IGuiEngine::Current(); }
GuiDialogProc Proc(uintptr_t address) { return reinterpret_cast<GuiDialogProc>(address); }

constexpr int BAR_DIALOG = 0x3B;
constexpr int TOOLTIP_DIALOG = 0x39;
constexpr int NOTICE_DIALOG = 0x48;
constexpr int WAIT_DIALOG = 0x4A;
constexpr uintptr_t BAR_PROC = 0x0055E150;

/* GuiEngine2 entry points of the game's dialogs, on the GUI engine (members of engine::IGuiEngine) */
void MoveDialog(int dialog, int x, int y)
{
    Gui().MoveDialog(dialog, x, y);
}
void GetDialogRect(int dialog, engine::Rectangle &rectangle)
{
    Gui().GetDialogRect(dialog, &rectangle);
}
void SetDlgToIgnore(int dialog, bool ignore)
{
    Gui().SetDlgToIgnore(dialog, ignore);
}
void SetSliderPosition(int dialog, int ctrl, int value)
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
    if (sliderDialog == -1)
        return;
    Gui().SelectControl(0, 0x25E, true);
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
    Gui().SelectControl(0, 0x266, (flags & 1) != 0);
    Gui().SelectControl(0, 0x268, ((flags >> 1) & 1) != 0);
    Gui().SelectControl(0, 0x267, ((flags >> 2) & 1) != 0);
    Gui().SelectControl(0, 0x269, ((flags >> 3) & 1) != 0);
    MenuButtonFlags() = flags;
}

namespace {

/* hides the rows in use, copies the rows into the menu list and sets the row count (CMenuItemList::SetRows, 0x562560) */
void SetMenuRows(int32_t count, const CMenuItemList::Row *rows)
{
    CMenuItemList::Instance().SetRows(count, rows);
}

/* the menu dialog (the id at +0x38 of the handler at 0xA32A30) */
int32_t MenuDialog() { return CGuiEventHandler::Current()->menuDialog; }

} /* namespace */

/* 0x562AD0 (cdecl, no arguments; ret 0; mov al,1). Three rows (dialog, 0x3BE + k, 0x3C2 + k) are set, then Refresh at the scroll
 * position 0xA30C84, RenderGui, control 0x3C9 is shown and selected. The rows' item fields are not set (the original leaves stack garbage
 * there; WrapItem stores them). */
bool CGuiEventHandler::ShowMenuRows3()
{
    const int32_t dialog = MenuDialog();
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
    const int32_t dialog = MenuDialog();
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
    const int32_t dialog = MenuDialog();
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
    const int32_t dialog = MenuDialog();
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

/* the x87 chains of 0x55C990 (the same instructions as the original; _ftol truncates st(0) to eax and pops it) */
#define X87_CALL_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "memory"

// Origin (inferred): compiler-generated (same chain as S4R_CGuiEventHandler_UpdateWaitText (0x55C990, listed above))
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original 0x0055C990-0x0055CA6A (75 insns, too long to list; end from ret + padding)
/* st(0) = start - tick * 0.071 (the flag at 0xA18224 is set) */
int32_t CountdownTicks(int32_t start, int32_t tick)
{
    int32_t result;
    __asm__ volatile("fildl  %[start]\n\t"
                     "fildl  %[tick]\n\t"
                     "fmuls  0x005D6548\n\t"
                     ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop */
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [start] "m"(start), [tick] "m"(tick), [ftol] "m"(kFtol)
                     : X87_CALL_CLOBBERS);
    return result;
}

// Origin (inferred): compiler-generated (same chain as S4R_CGuiEventHandler_UpdateWaitText (0x55C990, listed above))
// Float->int: _ftol truncation (call 0x5B043E, 2x)
// Original 0x0055C990-0x0055CA6A (75 insns, too long to list; end from ret + padding)
/* st(0) = tick * 0.071 (the flag at 0xA18224 is clear) */
int32_t ScaledTicks(int32_t tick)
{
    int32_t result;
    __asm__ volatile("fildl  %[tick]\n\t"
                     "fmuls  0x005D6548\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [tick] "m"(tick), [ftol] "m"(kFtol)
                     : X87_CALL_CLOBBERS);
    return result;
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
void CloseIfOpen(int32_t &dialog)
{
    if (dialog != -1) {
        Gui().CloseDialog(dialog);
        dialog = -1;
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
    if (panelDialog != -1) {
        Gui().CloseDialog(panelDialog);
        panelDialog = 0;
    }
    CloseIfOpen(noticeDialog);
    CloseIfOpen(dialog28);
    CloseIfOpen(sliderDialog);
    if (dialog30 != -1) {
        engine::CEvn_Logic command(0x1E2, 0, 0);
        engine::IEventEngine::Current()->SendAMessage(command);
        reportPanel = 0;
        Gui().CloseDialog(dialog30);
        dialog30 = -1;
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
    if (flag == 0 && menuDialog != -1 && engine::IEventEngine::Current() != NULL) {
        Send(engine::EvnEventType::kMenuToBar);
        Send(engine::EvnEventType::kOpenMenu);
        Send(engine::EvnEventType::kMessageRefresh);
    }
    const int32_t height = screen[3]; /* read after the messages; the later uses of the menu and bar dialogs take this value */
    if (height <= 600) {
        if (dialog30 != -1) {
            SendLogic(0x1E2, 0);
            reportPanel = 0;
            Gui().CloseDialog(dialog30);
            dialog30 = -1;
        }
        CloseIfOpen(dialog34);
    } else {
        if (dialog30 == -1) {
            Gui().OpenDialog(1, S4R_DialogProc_55F170);
            dialog30 = 1;
            SendLogic(0x1E2, 1);
            reportPanel = 1;
        }
        if (height <= 768) {
            CloseIfOpen(dialog34);
        } else if (dialog34 == -1) {
            Gui().OpenDialog(2, S4R_Dialog02_CameraMessageProc);
            dialog34 = 2;
        }
    }

    engine::Rectangle rect;
    /* the camera dialog is the lowest part of the side panel: the map may take the whole width where it ends */
    if (dialog34 != -1) {
        GetDialogRect(dialog34, rect);
        engine::gfxengine::SidePanelSize::Instance().height = rect.bottom + 1;
    }
    if (noticeDialog != -1) {
        GetDialogRect(NOTICE_DIALOG, rect);
        const int32_t half = rect.Width() / 2;
        MoveDialog(NOTICE_DIALOG, (screen[2] - 0xD2) / 2 - half + 0xD2, 10);
    }
    if (waitDialog != -1) {
        GetDialogRect(WAIT_DIALOG, rect);
        MoveDialog(WAIT_DIALOG, screen[2] - rect.Width(), 0);
    }
    if (menuDialog != -1) {
        GetDialogRect(menuDialog, rect);
        MoveDialog(menuDialog, 0xD1, height - rect.Height());
    } else if (barDialog != -1) {
        GetDialogRect(BAR_DIALOG, rect);
        MoveDialog(BAR_DIALOG, 0xD1, height - rect.Height());
    }
    if (MenuSetWord() != 0) {
        GetDialogRect(0x49, rect);
        const int32_t y = screen[3] - rect.Height();
        const int32_t x = screen[2] - rect.Width();
        MoveDialog(0x49, x, y);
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
    if (panelDialog != -1) {
        Gui().CloseDialog(panelDialog);
        panelDialog = -1;
    }
    switch (record[0]) {
    case 0: Gui().OpenDialog(0x24, S4R_PanelDialog24MessageProc); panelDialog = 0x24; break;
    case 1: Gui().OpenDialog(0x25, S4R_SoundDialog25MessageProc); panelDialog = 0x25; break;
    case 2: Gui().OpenDialog(0x26, S4R_OptionsDialog26_MessageProc); panelDialog = 0x26; break;
    case 3: Gui().OpenDialog(0x27, S4R_OptionsDialog27_MessageProc); panelDialog = 0x27; break;
    case 4: Gui().OpenDialog(0x3A, S4R_Dialog3A_MessageProc); panelDialog = 0x3A; break;
    case 5: Gui().OpenDialog(0x21, S4R_InGameSaveDialog_MessageProc); panelDialog = 0x21; break;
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
    if (subDialog != -1) {
        Gui().CloseDialog(subDialog);
        subDialog = -1;
    }
    switch (record[1]) {
    case 0x0B: Gui().OpenDialog(0x2E, S4R_Dialog2E_MessageProc); subDialog = 0x2E; break;
    case 0x0C: Gui().OpenDialog(0x2F, S4R_Dialog2F_MessageProc); subDialog = 0x2F; break;
    case 0x0D: Gui().OpenDialog(0x36, S4R_Dialog36_MessageProc); subDialog = 0x36; break;
    case 0x0E: Gui().OpenDialog(0x35, S4R_Dialog35_MessageProc); subDialog = 0x35; break;
    case 0x0F: Gui().OpenDialog(0x32, S4R_Dialog32_MessageProc); subDialog = 0x32; break;
    case 0x10: Gui().OpenDialog(0x30, S4R_Dialog30_MessageProc); subDialog = 0x30; break;
    case 0x11: Gui().OpenDialog(0x33, S4R_VehicleBarDialogProc); subDialog = 0x33; break;
    case 0x19: Gui().OpenDialog(0x37, S4R_Dialog37_MessageProc); subDialog = 0x37; break;
    case 0x1A: Gui().OpenDialog(0x38, S4R_Dialog38_MessageProc); subDialog = 0x38; break;
    case 0x1B: Gui().OpenDialog(0x34, S4R_Dialog34_MessageProc); subDialog = 0x34; break;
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
    if (waitDialog != -1) {
        uint32_t tick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
        if (tick - lastProgressTick >= 0x0E) {
            UpdateWaitText(tick);
            lastProgressTick = tick;
        }
    }
    if (barDialog == -1 || barBlinking == 0)
        return 0;
    if (--BarBlinkCounter() > 0)
        return 0;
    if (BarBlinkFlag() != 0) {
        Gui().SetImages(BAR_DIALOG, 0x37B, 0x148, 0x149);
        BarBlinkFlag() = 0;
    } else {
        Gui().SetImages(BAR_DIALOG, 0x37B, 0x14A, 0x14B);
        BarBlinkFlag() = 1;
    }
    BarBlinkCounter() = 5;
    return 0;
}

uint8_t CGuiEventHandler::OnPanelClosed()
{
    sliderDialog = 0;
    Gui().OpenDialog(9, S4R_Dialog09_MessageProc);
    panelDialog = -1;
    if (netGame != 0)
        SetDlgToIgnore(0x24, true);
    RefreshPanel();
    if (reportPanel != 0)
        SendLogic(0x1E2, 1);
    if (barDialog != -1)
        return 0;
    Gui().OpenDialog(BAR_DIALOG, Proc(BAR_PROC));
    barDialog = BAR_DIALOG;
    Redraw(1);
    return 0;
}

uint8_t CGuiEventHandler::ResetPanelButtons()
{
    if (subDialog != -1) {
        if (subDialog == 0x34) {
            Gui().ResetRadioGroup(0x34, 0x2A0);
            SendLogic(0x1CC, 0);
            Send(engine::EvnEventType::kCloseSubDialog);
        }
        if (subDialog == 0x38) {
            Gui().ResetRadioGroup(0x38, 0x3A4);
            return 0;
        }
    }
    switch (panelDialog) {
    case 9:   Gui().ResetRadioGroup(9, 0x177); break;
    case 0xA: Gui().ResetRadioGroup(0xA, 0x1EC); break;
    case 0xB: Gui().ResetRadioGroup(0xB, 0x1B3); break;
    case 0xC: Gui().ResetRadioGroup(0xC, 0x221); break;
    case 0xD: Gui().ResetRadioGroup(0xD, 0x1F9); break;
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
    if (noticeDialog != -1)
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

uint8_t CGuiEventHandler::ShowMenuDialog(int dialog, bool network)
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
    if (barDialog != -1) {
        Gui().CloseDialog(BAR_DIALOG);
        barDialog = -1;
        barBlinking = 0;
    }
    if (menuDialog != -1)
        return 1;
    /* one dialog per screen width, per menu set and per kind of game */
    const bool network = netGame != 0;
    const bool second = MenuSetWord() != 0;
    if (screen[2] >= 0x500)
        return ShowMenuDialog(second ? (network ? 0x46 : 0x40) : (network ? 0x47 : 0x41), network);
    if (screen[2] >= 0x400)
        return ShowMenuDialog(second ? (network ? 0x44 : 0x3E) : (network ? 0x45 : 0x3F), network);
    return ShowMenuDialog(second ? (network ? 0x42 : 0x3C) : (network ? 0x43 : 0x3D), network);
}

uint8_t CGuiEventHandler::SetMenuText(const engine::CEvn_Event &message)
{
    if (menuDialog == -1)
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
    if (menuDialog != -1)
        return LeaveMenu(message);
    if (barDialog != -1)
        return 1;
    PlayGuiSound(4);
    Gui().OpenDialog(BAR_DIALOG, Proc(BAR_PROC));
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
        if (menuDialog == -1) {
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
    if (menuDialog == -1)
        return 1;
    return LeaveMenu(message);
}

uint8_t CGuiEventHandler::OnTooltip(const engine::CEvn_Event &message)
{
    if (netGame == 0)
        return 1;
    if (message.lParam == 1) {
        if (tooltipDialog == -1) {
            Gui().OpenDialog(TOOLTIP_DIALOG, &CGuiEventHandler::TooltipDialogProc);
            tooltipDialog = TOOLTIP_DIALOG;
        }
        MoveDialog(TOOLTIP_DIALOG, static_cast<int32_t>(message.wParam >> 16), static_cast<uint16_t>(message.wParam));
        return 1;
    }
    if (tooltipDialog != TOOLTIP_DIALOG)
        return 1;
    Gui().CloseDialog(TOOLTIP_DIALOG);
    tooltipDialog = -1;
    return 1;
}

uint8_t CGuiEventHandler::HandleEvent(const engine::CEvn_Event &message)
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
        if (panelDialog != -1)
            RefreshTypePanel(message);
        return 1;
    case engine::EvnEventType::kZoom:
        if (sliderDialog != -1)
            SetSliderPosition(sliderDialog, 0x265, static_cast<int>(message.lParam));
        return 1;
    case engine::EvnEventType::kInfoSubPanelRefresh:
        if (subDialog != -1)
            RefreshTypePanel(message);
        return 1;
    case engine::EvnEventType::kInfoSubPanelOpen:
        ReplaceSubPanel(message);
        return 1;
    case engine::EvnEventType::kCloseSubDialog:
        if (subDialog != -1) {
            Gui().CloseDialog(subDialog);
            subDialog = -1;
        }
        return 1;
    case engine::EvnEventType::kShowNotice: return ShowNotice(message);
    case engine::EvnEventType::kSetMenuText: return SetMenuText(message);
    case engine::EvnEventType::kMenuAddItem:
        if (netGame != 0)
            return 0;
        if (menuDialog == -1) {
            RequestMenu();
            return 0;
        }
        PlayGuiSound(5);
        return OnBarClick(message);
    case engine::EvnEventType::kMenuAddItemQuiet: return OnBarClick(message);
    case engine::EvnEventType::kMenuRemoveItem:
        if (netGame != 0 || menuDialog == -1)
            return 0;
        return LeaveMenu(message);
    case engine::EvnEventType::kMessageLineRefresh:
    case engine::EvnEventType::kMessageLinePopup:
    case 0x279:
    case 0x27A: return OnKey(message);
    case engine::EvnEventType::kOpenMenu: return ShowMenu();
    case engine::EvnEventType::kMenuToBar:
        if (menuDialog != -1) {
            Gui().CloseDialog(menuDialog);
            menuDialog = -1;
            Gui().OpenDialog(BAR_DIALOG, Proc(BAR_PROC));
            barDialog = BAR_DIALOG;
            Gui().SetImages(BAR_DIALOG, 0x37B, 0x148, 0x149);
            Redraw(1);
            barBlinking = 0;
        }
        return 1;
    case engine::EvnEventType::kPanelOpen:
        if (panelFlag != 0 && panelDialog != -1)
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
        if (sliderDialog != -1)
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
        if (waitDialog == -1) {
            Gui().OpenDialog(WAIT_DIALOG, &CGuiEventHandler::WaitDialogProc);
            waitDialog = WAIT_DIALOG;
            Redraw(1);
        }
        return 1;
    case engine::EvnEventType::kWaitClose:
        s_showPerformanceDisplay = false; /* rebuild only */
        if (waitDialog != -1) {
            Gui().CloseDialog(WAIT_DIALOG);
            waitDialog = -1;
        }
        return 1;
    case engine::EvnEventType::kStatisticsUpdate:
        if (panelDialog == 0x1C)
            DrawPanel1C();
        else if (panelDialog == 0x4B)
            DrawPanel4B();
        else if (panelDialog == 0x4C)
            DrawPanel4C();
        return 0;
    case 0x278:
        Gui().SelectControl(4, 0x2EC, true);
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
    return s_showPerformanceDisplay && handler != nullptr && handler->waitDialog != -1 && WaitCountdownActive() == 0;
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
    uint8_t result = self->HandleEvent(*message);
    S4R_NO_TAIL_JUMP();
    return result;
}

CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_DeletingDestructor(CGuiEventHandler *self, uint32_t flags)
{
    CGuiEventHandler *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CGuiEventHandler_Slot2(CGuiEventHandler *self)
{
    int32_t result = self->Slot2();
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
    CGuiEventHandler *const result = self->Construct(netGameFlag);
    S4R_NO_TAIL_JUMP();
    return result;
}
