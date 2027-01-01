/* CGuiEventHandler.hpp - the GUI event handler of S4_Main.exe (RTTI CGuiEventHandler, vtable 0x602040). Rebuilt here: vtable
 * slot 0 (0x55F860, the event dispatcher), slot 1 (0x55F7F0, the deleting destructor), slot 2 (0x560930), the body of the
 * destructor 0x55F810 (ResetFields: stores the vtable and clears the fields) and the notice text 0x554500 (SetNoticeText).
 * Field names are guesses from how slot 0 uses them. */
#pragma once

#include "engine/IEngineEventHandler.hpp"
#include "game/InGameDialogState.hpp"
#include "CMenuItemList.hpp"
#include "msvc6.h"
#include "engine/GuiDialog.hpp"

namespace engine {
struct CEvn_Event;
}

class CGuiEventHandler final : public engine::IEngineEventHandler {
public:
    /* the handler object the game keeps at 0xA32A30 (MenuDialog, CStateGame's options and the in-game panel); NULL when none */
    static CGuiEventHandler * &Current() { static CGuiEventHandler *value{}; return value; } /* 0xA32A30 */

    /* the flags of the last SelectMenuButtons call (0xA30C90, written only there in the rebuilt code) */
    static uint32_t &MenuButtonFlags() { return ::game::InGameDialogState::Instance().menuButtonFlags; }
    /* the scroll position given to CMenuItemList::Refresh by the row functions (0xA30C84) */
    static int32_t &MenuScrollPosition() { return ::CMenuItemList::Instance().scroll; }
    /* the font word of menu row k, controls 0x3BE + k (0xA18284, 0xA18294, 0xA182A4, 0xA182B4) */
    static int32_t &MenuRowFont(unsigned k) { return ::CMenuItemList::Instance().RowAt(static_cast<int32_t>(k))->ctrlB; }
    /* the wait dialog's countdown: non-zero picks the countdown from the start tick (guess: a flag) (0xA18224) */
    static uint8_t &WaitCountdownActive() { return ::game::InGameDialogState::Instance().waitCountdownActive; }
    /* the countdown's start value in seconds (0xA18228) */
    static int32_t &WaitCountdownStart() { return ::game::InGameDialogState::Instance().waitCountdownStart; }

    /* 0x5634D0 (cdecl, no arguments; ret 0; not virtual): closes the dialog at +0x28 (dialog28) of the handler at 0xA32A30 when it
       is open, and sets it to -1. The eax of the original (the CloseDialog result) is not read by any caller. */
    static void CloseDialog28();

    uint8_t panelFlag;         /* +0x04: set and cleared by messages 0x25A, 0x25B and 0x26C; 0x26B needs it */
    uint8_t reportPanel;       /* +0x05: message 0x27 sends event 0x1E2 when set */
    uint8_t pad06[2];
    int32_t screen[4];         /* +0x08: copied from the rectangle of message 0x272; screen[2] is the width */
    uint32_t lastProgressTick; /* +0x18: the tick of the last progress update of the wait dialog */
    engine::GuiDialog panelDialog;       /* +0x1C: -1 when none (9..0xD, 0x1C, 0x4B, 0x4C seen) */
    engine::GuiDialog subDialog;         /* +0x20 */
    engine::GuiDialog sliderDialog;      /* +0x24 */
    engine::GuiDialog dialog28;          /* +0x28: a dialog id, -1 when none (closed by CloseDialog28, 0x5634D0) */
    engine::GuiDialog noticeDialog;      /* +0x2C: dialog 0x48 */
    engine::GuiDialog dialog30;          /* +0x30: dialog 1, open when the screen is higher than 600 (0x561430); -1 when none */
    engine::GuiDialog dialog34;          /* +0x34: dialog 2, open when the screen is higher than 768; -1 when none */
    engine::GuiDialog menuDialog;        /* +0x38: one of 0x3C..0x47 */
    engine::GuiDialog pad3c[2];
    engine::GuiDialog barDialog;         /* +0x44: dialog 0x3B */
    engine::GuiDialog tooltipDialog;     /* +0x48: dialog 0x39 */
    engine::GuiDialog waitDialog;        /* +0x4C: dialog 0x4A */
    uint8_t netGame;           /* +0x50: picks the menu dialog set and blocks several messages */
    uint8_t barBlinking;       /* +0x51: the bar dialog's button blinks */
    uint8_t pad52;             /* +0x52: cleared by ResetFields; read by HandleMenuMessage (0x562110) and set by 0x55C970 */

    /* slot 0, 0x55F860 (stdcall: this and the message are stack arguments, ecx is not read; ret 8). Returns al. */
    uint8_t CC_STDCALL HandleEvent(engine::CEvn_Event &message) override;

    /* slot 1: 0x55F7F0 (thiscall, one stack argument: flags; ret 4) is the deleting form; it runs the body 0x55F810, which is
     * ResetFields, and deletes the object when bit 0 of flags is set */
    virtual ~CGuiEventHandler() { ResetFields(); }

    /* slot 2, 0x560930 (thiscall, no arguments; ret 0): returns 0 and changes nothing */
    virtual int32_t ReturnZero();

    /* 0x560940 (thiscall, no arguments; ret 0): when the slider dialog is open, selects control 0x25E of dialog 0 */
    void RefreshPanel();

    /* 0x560960 (thiscall, no arguments; ret 0): sends the messages 0x1CC (CEvn_Logic) and 0x260, resets the radio group 0x25E of dialog 0 when
       the slider dialog (+0x24) is open, closes the panel dialog (+0x1C) and dialog28 (+0x28) when open and sets them to -1. Defined in
       game/GuiRefreshPanelReset.cpp. */
    void ResetPanelDialogs();

    /* 0x562110 (thiscall, one stack argument: the message; ret 4; returns bool): by the message's wParam, 0x1B selects controls 0x263 of
       dialog 0 and 0x3A2 of dialog 8, 0x75 does the same with 0x3A3 unless netGame, 0x76 (unless pad52) sends 0x274 when the wait dialog
       is open, else 0x273 and clears the flag through 0x55C970. Other values return false. Defined in game/GuiRefreshMenuMessage.cpp. */
    uint8_t HandleMenuMessage(const engine::CEvn_Event &message);

    /* 0x55F810 (thiscall, no arguments; ret 0): the body of the destructor. Sets the dialog ids and pad dwords to -1
     * (+0x1C..+0x4C), clears +0x18, +4, +5, +0x50, +0x51 and +0x52. Does not touch +8..+0x17. */
    void ResetFields();

    /* 0x55F7A0 (thiscall, one stack argument: netGame; ret 4; returns this): the constructor. The same stores as ResetFields,
     * and +0x50 takes the argument. */
    explicit CGuiEventHandler(uint8_t netGameFlag);

    /* 0x554500 (cdecl, one stack argument: the message's wParam; ret 0; eax = true): the notice dialog 0x48 gets the text of
     * control 0x703: CTextManager vtable slot 1 with 0x7AC when the argument is 1, else with 0x78E. Does not use an object. */
    static bool SetNoticeText(uint32_t which);

    /* 0x561270 (thiscall, no arguments; ret 0): closes the open dialogs of this handler and resets their ids (see the .cpp) */
    void ReleasePanel();
    /* 0x56D9A0 (cdecl, no arguments; ret 0): moves the tooltip dialog 0x39 by 10 pixels up/left or down/right in turn */
    static void ShakeTooltip();
    /* the tooltip shake's countdown (0x66197C): ShakeTooltip counts it down and restarts it at 3 */
    static int32_t &TooltipShakeCounter() { static int32_t value = 3; return value; }
    /* the tooltip shake's direction flag at 0xA30E2E (name is a guess from the use: toggled by ShakeTooltip) */
    static uint8_t &TooltipShakeFlag() { return ::game::InGameDialogState::Instance().tooltipShake; }
    /* the bar blink's image flag at 0xA18276 (name is a guess from the use: toggled by the bar blink) */
    static uint8_t &BarBlinkFlag() { return ::game::InGameDialogState::Instance().barBlinkFlag; }
    /* the bar blink's countdown (0x661780): the blink of the bar dialog restarts it at 5 */
    static inline int32_t s_barBlinkCounter = 5; /* 0x00661780 */
    static int32_t &BarBlinkCounter() { return s_barBlinkCounter; }
    /* 0x563500 (cdecl, one stack argument: flags; ret 0; no caller reads eax): sets controls 0x266..0x269 of dialog 0 from bits 0..3 */
    static void SelectMenuButtons(uint32_t flags);
    /* 0x562AD0 (cdecl, no arguments; ret 0; eax = true): the menu list gets three rows (controls 0x3BE..0x3C4 of the menu dialog),
     * CMenuItemList::Refresh at the scroll position 0xA30C84, then the engine renders, shows and selects control 0x3C9. */
    static bool ShowMenuRows3();
    /* 0x562B90 (cdecl, no arguments; ret 0; eax = true): control 0x3C9 gets the empty text and is hidden, the engine renders, the menu
     * list gets four rows (controls 0x3BE..0x3C5), then CMenuItemList::Refresh at the scroll position 0xA30C84. */
    static bool ShowMenuRows4();
    /* 0x562A00 (cdecl, no arguments; ret 0; no result): nothing when the text manager does not exist (0xA32A3C). Otherwise control 0x3C9 of
     * the menu dialog is hidden, four rows (controls 0x3BE..0x3C5, the item fields left 0 here) go to the menu list, CMenuItemList::Refresh
     * runs at the scroll position 0, and the edit properties of control 0x3C9 are set to 0x60 and 0x7F. */
    static void ShowMenuEditRows();
    /* 0x562C70 (cdecl, two stack arguments: the control 0x3BE..0x3C1 and the flag; ret 0): the font template of the controls 0x3BE..0x3C1
     * of the menu dialog. The font is 10 for a set flag, else 9. A control gets it when its font (0xA18284, 0xA18294, 0xA182A4 or 0xA182B4
     * by index) equals the font of the given control (0 when the control is outside 0x3BE..0x3C1). */
    static void SetMenuFonts(uint32_t control, uint8_t large);
    /* 0x56D5F0 (cdecl, two stack arguments; ret 0): SetFontTemplate of the control on the menu dialog: 13 when the flag byte is set,
       else 11 (control 0x6AF) or 14 */
    static void SetMenuControlFont(int32_t control, uint8_t flag);
    /* 0x56D530 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the font templates of
       the menu dialog's controls 0x6AF (11) and 0x6B0 (14) are set, then the event 0x276 (wParam 0, lParam 0) goes to the event engine (0xA32A10) */
    static void SetMenuFontsAndSendEvent();
    /* 0x55C990 (cdecl, one stack argument: the tick; ret 0): the text of the wait dialog 0x4A (control 0x8B) */
    static void UpdateWaitText(uint32_t tick);
    /* rebuild only: the wait dialog is open as the map timer the player asked for with F7: not a script's countdown, and not
       the dialog opened by anything else */
    static bool ShowsPerformanceDisplay();
    /* rebuild only: set by the F7 key, cleared when the dialog closes (a static member: the layout of the handler is the
       game's) */
    static inline bool s_showPerformanceDisplay = false;
    /* 0x56DA60 (GuiDialogProc of the tooltip dialog 0x39, cdecl, three arguments: event, control, param; ret; returns al): false when the
       event engine (0xA32A10) does not exist. 0 (open): the tooltip shake flag is cleared. 8: the plain tooltip is the text of param (-1:
       empty). 9: the same on the ext tooltip. Other events: true. */
    static bool TooltipDialogProc(int32_t event, int32_t ctrl, int32_t param);
    /* 0x55CA70 (GuiDialogProc of the wait dialog 0x4A, cdecl, three arguments: event, control, param; ret; returns al): false when the event
       engine does not exist. 0 (open): the countdown flag and start are cleared, and control 0x8B gets font template 7. 8: the plain tooltip
       is emptied. 9: the ext tooltip is emptied. Other events: true. */
    static bool WaitDialogProc(int32_t event, int32_t ctrl, int32_t param);
    /* 0x562920 (cdecl, one stack argument: the message; ret 0; no caller reads eax): the menu handler of messages 0x264..0x27A */
    static void MenuMessage(const engine::CEvn_Event *message);

    /* the panel images of message 0x277. Each is a forwarder (a jmp in the original) to a graph body (CLocalStatisticGraph,
       CPlayerStatisticGraph); the forwarders are cdecl, no arguments, ret 0. */
    static void DrawPanel4C(); /* 0x5691E0 -> 0x5687D0 */
    static void DrawPanel4B(); /* 0x56A950 -> 0x569E20 */
    static void DrawPanel1C(); /* 0x56C130 -> 0x56B600 */

private:
public:
    /* 0x560D90 (thiscall, the message; ret 4): closes the panel dialog, then opens the one of the record's (lParam) type at
       +4; types 0x1C are picked by the signed byte at +8. A null record changes nothing (CGuiEventHandler_Panels.cpp). */
    void OpenTypePanel(const engine::CEvn_Event &message);
    /* 0x5618F0 (thiscall, the message; ret 4): runs the refresh function of the panel of the record's type (+4) */
    void RefreshTypePanel(const engine::CEvn_Event &message);
    /* 0x561B10 (thiscall, the message; ret 4): runs the refresh function of the info panel of the record's key (+0, 0..5) */
    void RefreshInfoPanel(const engine::CEvn_Event &message);
    /* 0x561430 (thiscall, one stack argument: the flag; ret 4): lays out the dialogs for the screen size (see the .cpp) */
    void Redraw(uint8_t flag);
    /* 0x560C70 (thiscall, one stack argument: the message's lParam record; ret 4): the info panel dialog (panelDialog, +0x1C).
     * Closes the open one, then opens the dialog of the record's key dword +0 (0..5) and stores its id. */
    void ReplacePanel(const engine::CEvn_Event &message);
    /* 0x560AA0 (thiscall, one stack argument: the message; ret 4): the sub panel dialog (subDialog, +0x20). Same as ReplacePanel,
     * with the key in dword +4 (0x0B..0x1B, dialogs 0x2E..0x38); a null record changes nothing (the open dialog stays). */
    void ReplaceSubPanel(const engine::CEvn_Event &message);
    /* 0x561B70 (thiscall, one stack argument: the message; ret 4; returns bool): message 0x0D sends 0x269 and shows the menu rows
     * (ShowMenuRows3) outside a network game; wParam 0x41..0x7A selects the controls of its key group. Defined in
     * CGuiEventHandler_Shortcut.cpp. */
    uint8_t OnShortcut(const engine::CEvn_Event &message);

private:
    /* callees that are not rebuilt, called at their original addresses */
    uint8_t Call562110(const engine::CEvn_Event &message);

    uint8_t OnTick();                                           /* message 0x15 */
    uint8_t OnPanelClosed();                                    /* message 0x27 */
    uint8_t ResetPanelButtons();                                /* message 0x259 */
    uint8_t ShowNotice(const engine::CEvn_Event &message);      /* message 0x261 */
    uint8_t ShowMenu();                                         /* message 0x269 */
    uint8_t ShowMenuDialog(engine::GuiDialog dialog, bool network);
    uint8_t SetMenuText(const engine::CEvn_Event &message);     /* message 0x263 */
    uint8_t OnBarClick(const engine::CEvn_Event &message);      /* messages 0x264 (after the sound) and 0x265 */
    uint8_t OnKey(const engine::CEvn_Event &message);           /* messages 0x267, 0x268, 0x279 and 0x27A */
    uint8_t LeaveMenu(const engine::CEvn_Event &message);
    uint8_t OnTooltip(const engine::CEvn_Event &message);       /* message 0x26E */
};

static_assert(sizeof(CGuiEventHandler) == 0x54, "the object is 0x54 bytes");
static_assert(offsetof(CGuiEventHandler, panelFlag) == 0x04, "CGuiEventHandler::panelFlag");
static_assert(offsetof(CGuiEventHandler, screen) == 0x08, "CGuiEventHandler::screen");
static_assert(offsetof(CGuiEventHandler, panelDialog) == 0x1C, "CGuiEventHandler::panelDialog");
static_assert(offsetof(CGuiEventHandler, dialog30) == 0x30, "CGuiEventHandler::dialog30");
static_assert(offsetof(CGuiEventHandler, menuDialog) == 0x38, "CGuiEventHandler::menuDialog");
static_assert(offsetof(CGuiEventHandler, barDialog) == 0x44, "CGuiEventHandler::barDialog");
static_assert(offsetof(CGuiEventHandler, netGame) == 0x50, "CGuiEventHandler::netGame");

/* the hook entry points; the original addresses are in the comments */
void CC_THISCALL S4R_CGuiEventHandler_Redraw(CGuiEventHandler *self, uint8_t flag);                          /* 0x561430 */
void CC_THISCALL S4R_CGuiEventHandler_ReplacePanel(CGuiEventHandler *self, const engine::CEvn_Event *message);    /* 0x560C70 */
void CC_THISCALL S4R_CGuiEventHandler_ReplaceSubPanel(CGuiEventHandler *self, const engine::CEvn_Event *message); /* 0x560AA0 */
CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_DeletingDestructor(CGuiEventHandler *self, uint32_t flags); /* 0x55F7F0 */
int32_t CC_THISCALL S4R_CGuiEventHandler_Slot2(CGuiEventHandler *self); /* 0x560930: ReturnZero */
void CC_THISCALL S4R_CGuiEventHandler_RefreshPanel(CGuiEventHandler *self);                                    /* 0x560940 */
void CC_CDECL S4R_CGuiEventHandler_DrawPanel4C();                                                              /* 0x5691E0 */
void CC_CDECL S4R_CGuiEventHandler_CloseDialog28();                                                            /* 0x5634D0 (ret 0) */
void CC_CDECL S4R_CGuiEventHandler_DrawPanel4B();                                                              /* 0x56A950 */
void CC_CDECL S4R_CGuiEventHandler_DrawPanel1C();                                                              /* 0x56C130 */
void CC_THISCALL S4R_CGuiEventHandler_ReleasePanel(CGuiEventHandler *self);                                    /* 0x561270 */
void CC_CDECL S4R_CGuiEventHandler_ShakeTooltip();                                                             /* 0x56D9A0 */
void CC_CDECL S4R_CGuiEventHandler_SelectMenuButtons(uint32_t flags);                                          /* 0x563500 */
void CC_CDECL S4R_CGuiEventHandler_UpdateWaitText(uint32_t tick);                                              /* 0x55C990 */
bool CC_CDECL S4R_CGuiEventHandler_TooltipDialogProc(int32_t event, int32_t ctrl, int32_t param); /* 0x56DA60 */
bool CC_CDECL S4R_CGuiEventHandler_WaitDialogProc(int32_t event, int32_t ctrl, int32_t param);    /* 0x55CA70 */
bool CC_CDECL S4R_BarracksProduction_MessageProc(int msg, int wParam, int lParam);                                       /* 0x54AA40 */
bool CC_CDECL S4R_ToolProduction_MessageProc(int msg, int wParam, int lParam);                                       /* 0x54CF00 */
bool CC_CDECL S4R_TradeGoods_MessageProc(int msg, int wParam, int lParam);                                       /* 0x54FBF0 */
bool CC_CDECL S4R_TradeCargo_MessageProc(int msg, int wParam, int lParam);                                       /* 0x550B40 */
bool CC_CDECL S4R_Chat_MessageProc(int msg, int wParam, int lParam);                                       /* 0x55C0B0 */
bool CC_CDECL S4R_EyeCatcher_MessageProc(int msg, int wParam, int lParam);                                       /* 0x54E250 */
bool CC_CDECL S4R_SidebarGroups_MessageProc(int msg, int wParam, int lParam);                                       /* 0x551360 */
bool CC_CDECL S4R_Magic_MessageProc(int msg, int wParam, int lParam);                                       /* 0x5524F0 */
bool CC_CDECL S4R_MessageFilter_MessageProc(int event, int ctrl, int param);                                       /* 0x566010 */
void CC_CDECL S4R_CGuiEventHandler_MenuMessage(const engine::CEvn_Event *message);                             /* 0x562920 */
uint8_t CC_STDCALL S4R_CGuiEventHandler_HandleEvent(CGuiEventHandler *self, const engine::CEvn_Event *message); /* 0x55F860 */
void CC_THISCALL S4R_CGuiEventHandler_ResetFields(CGuiEventHandler *self);                                    /* 0x55F810 */
CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_Construct(CGuiEventHandler *self, uint8_t netGameFlag);    /* 0x55F7A0 */
bool CC_CDECL S4R_CGuiEventHandler_SetNoticeText(uint32_t which);                                             /* 0x554500 */
bool CC_CDECL S4R_CGuiEventHandler_ShowMenuRows3();                                                            /* 0x562AD0 */
bool CC_CDECL S4R_CGuiEventHandler_ShowMenuRows4();                                                            /* 0x562B90 */
void CC_CDECL S4R_CGuiEventHandler_ShowMenuEditRows();                                                         /* 0x562A00 */
uint8_t CC_THISCALL S4R_CGuiEventHandler_OnShortcut(CGuiEventHandler *self, const engine::CEvn_Event *message); /* 0x561B70 */
void CC_CDECL S4R_CGuiEventHandler_SetMenuFonts(uint32_t control, uint8_t large);                              /* 0x562C70 */
void CC_CDECL S4R_CGuiEventHandler_SetMenuControlFont(int32_t control, uint8_t flag);                          /* 0x56D5F0 */
void CC_CDECL S4R_CGuiEventHandler_SetMenuFontsAndSendEvent();                                                 /* 0x56D530 */

void CC_THISCALL S4R_CGuiEventHandler_OpenTypePanel(CGuiEventHandler *self, const engine::CEvn_Event *message);    /* 0x560D90 */
void CC_THISCALL S4R_CGuiEventHandler_RefreshTypePanel(CGuiEventHandler *self, const engine::CEvn_Event *message); /* 0x5618F0 */
void CC_THISCALL S4R_CGuiEventHandler_RefreshInfoPanel(CGuiEventHandler *self, const engine::CEvn_Event *message); /* 0x561B10 */
