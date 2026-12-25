/*
 * game/PanelDialog24MessageProc.cpp - the message procedure of the panel dialog 0x24 (0x565330; cdecl: msg, wParam, lParam; returns
 * false without the event engine (0xA32A10), otherwise true). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out; the event objects are plain CEvn_Event values (no destructor work), so the port has no unwind guard.
 *   msg 0 (init): the busy flag (0xA30CA0) is cleared, then the texts of dialog 0x36 and the buttons of dialog 0x24 are refreshed.
 *   msg 1: GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the control is the low word of wParam, 0x48D..0x496 (others do nothing). Nothing happens while the busy flag is set.
 *       0x48D..0x495 play GUI sound 1 and send the event 0x1F (wParam, lParam) unless the game option already has the value:
 *         0x48D (4, 1) unless screenMode == 1; 0x48E (4, 2) unless screenMode == 2; 0x48F (4, 3) unless screenMode == 3;
 *         0x490 (0, 0) unless textureQuality == 0; 0x491 (0, 1) unless textureQuality == 1;
 *         0x492 (2, 0) unless objectHardware == 0; 0x493 (2, 1) unless objectHardware == 1;
 *         0x494 (1, 0) unless landscapeHardware == 0; 0x495 (1, 1) unless landscapeHardware == 1.
 *       0x496 sends the event (3, bit 16 of wParam) and plays GUI sound 1.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialog24Buttons.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/PanelDialog24MessageProc.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the controls of msg 3 (the low word of wParam) */
constexpr unsigned CTRL_FIRST = 0x48D;
constexpr unsigned CTRL_LAST = 0x496;
constexpr unsigned CTRL_TOGGLE_BIT16 = 0x496; /* the one control whose event takes bit 16 of wParam */

/* the message numbers */
constexpr int MSG_INIT = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_CONTROL = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;
constexpr unsigned BIT16 = 0x10000;
constexpr int SOUND_ON = 1;
constexpr unsigned EVENT_PANEL = 0x1F; /* the event type of the controls (meaning not known) */
constexpr int CONTROL_NONE = -1;

/* the busy flag of the panel (0xA30CA0): set by the button refresh, while the controls must not act */
uint8_t &BusyFlag() { return GAME_VAR(uint8_t, 0x00A30CA0); }

/* the game options (CStateGame + 0xE4); the original reads the fields through the CStateGame pointer, as here */
game::states::game::SGameOptions &Options() { return *game::states::game::CStateGame::Current()->Options(); }

/* 1 when bit 16 of the word is set, else 0 */
unsigned Bit16(unsigned word)
{
    return (word & BIT16) ? 1u : 0u;
}

/* the event 0x1F with the two words, sent to the event engine (its sender is the engine's current handle) */
void SendPanelEvent(unsigned wParam, unsigned lParam)
{
    engine::CEvn_Event ev(EVENT_PANEL, wParam, lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* msg 3: the control with its event (see the header comment) */
void ControlEvent(unsigned control, unsigned wParam)
{
    if (BusyFlag() != 0)
        return;
    if (control < CTRL_FIRST || control > CTRL_LAST)
        return;
    game::states::game::SGameOptions &opt = Options();
    switch (control) {
    case 0x48D:
        if (opt.screenMode == 1) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(4, 1);
        return;
    case 0x48E:
        if (opt.screenMode == 2) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(4, 2);
        return;
    case 0x48F:
        if (opt.screenMode == 3) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(4, 3);
        return;
    case 0x490:
        if (opt.textureQuality == 0) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(0, 0);
        return;
    case 0x491:
        if (opt.textureQuality == 1) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(0, 1);
        return;
    case 0x492:
        if (opt.objectHardware == 0) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(2, 0);
        return;
    case 0x493:
        if (opt.objectHardware == 1) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(2, 1);
        return;
    case 0x494:
        if (opt.landscapeHardware == 0) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(1, 0);
        return;
    case 0x495:
        if (opt.landscapeHardware == 1) return;
        S4R_GuiSound(SOUND_ON);
        SendPanelEvent(1, 1);
        return;
    default:
        break; /* 0x496 */
    }
    if (control == CTRL_TOGGLE_BIT16) {
        SendPanelEvent(3, Bit16(wParam));
        S4R_GuiSound(SOUND_ON);
    }
}

/* msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == CONTROL_NONE)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

} // namespace

/* 0x565330 (cdecl; the panel dialog 0x24; see the header comment above for the messages). */
bool CC_CDECL S4R_PanelDialog24MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_INIT:
        BusyFlag() = 0;
        S4R_RefreshDialog36Texts();
        S4R_RefreshDialog24Buttons();
        break;
    case MSG_SOUND:
        S4R_GuiSound(static_cast<int>(Bit16(static_cast<unsigned>(wParam))));
        break;
    case MSG_CONTROL:
        ControlEvent(static_cast<unsigned>(wParam) & WORD_MASK, static_cast<unsigned>(wParam));
        break;
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        break;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        break;
    default:
        break;
    }
    return true;
}
