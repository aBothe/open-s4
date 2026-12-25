/* CGuiEventHandler_InGameSave.cpp - the message procedure of the in-game save dialog 0x21 (0x55E880; cdecl: msg, wParam,
 * lParam; returns false only without the event engine (0xA32A10), otherwise true). It is the GuiDialogProc that
 * CGuiEventHandler::ReplacePanel opens for panel key 5 (dialog 0x21).
 *
 * Messages (GuiEngine2): 0 open: the body 0x55E6A0 (S4R_RefreshInGameSaveDialogBody). 1 hover: the GUI sound 1 when bit 16 of
 * wParam is set, else 0. 2 the name edit 0x392 (wParam low word): sound 2, then the OK button 0x390 is enabled when the text
 * is not empty and the chosen name (SaveListGlobals::saveName) takes the text. 3 click on control id (wParam low word):
 * 0x390 and 0x392 (OK) and 0x391 (see the file body), 0x393..0x39C select the save row 0..9, 0x39D and 0x39E scroll the
 * list up and down. 8 and 9 the tooltips. 10 wheel: the signed high word of wParam scrolls. All other messages return true.
 */
#include "s4.h"
#include "game/GuiRefreshInGameSave.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "game/savegame/LoadMenuGlobals.hpp"
#include "game/savegame/SaveListGlobals.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the dialog and its controls */
constexpr int32_t kDialog = 0x21;
constexpr int32_t kOkButton = 0x390;
constexpr int32_t kControl391 = 0x391;
constexpr int32_t kNameLabel = 0x392;
constexpr int32_t kFirstRow = 0x393;   /* the ten save rows 0x393..0x39C */
constexpr int32_t kLastRow = 0x39C;
constexpr int32_t kScrollUp = 0x39D;
constexpr int32_t kScrollDown = 0x39E;

/* the messages of GuiEngine2 that this procedure takes beyond the ones in GuiEngine.hpp */
constexpr int kEventNameEdit = 2;

/* the GUI sounds: 2 is the click sound that every handled control plays */
constexpr int kSoundClick = 2;

/* the scroll step of the list and the rows it shows */
constexpr int kScrollRows = 10;

/* the events sent to the event engine */
constexpr unsigned kEventSaveRequest = 0x29;  /* CEvn_Event, the save of the chosen name (single player) */
constexpr unsigned kEventSaveNetwork = 0x2A;  /* CEvn_Event, sent for the control 0x391 with a chosen name */

/* the sound of a word: 1 when bit 16 is set, else 0 */
int SoundOfWord(unsigned word)
{
    return (word & 0x10000) ? 1 : 0;
}

/* a plain CEvn_Event of the type (wParam 0, lParam 0) to the event engine */
void SendPlainEvent(unsigned type)
{
    engine::CEvn_Event ev(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the scroll position of the save list (0xA18258) is changed, the click sound plays and the ten rows are refreshed (0x55E5C0) */
void SetScroll(int value)
{
    game::savegame::LoadMenuGlobals::DialogScroll() = value;
    S4R_GuiSound(kSoundClick);
    S4R_RefreshInGameSaveRows();
}

/* scroll up by one row when the list is not at its top */
void ScrollUp()
{
    const int scroll = game::savegame::LoadMenuGlobals::DialogScroll();
    if (scroll > 0)
        SetScroll(scroll - 1);
}

/* scroll down by one row when the last visible row is not the last save */
void ScrollDown()
{
    const int scroll = game::savegame::LoadMenuGlobals::DialogScroll();
    if (scroll + kScrollRows < game::states::menus::SaveListGlobals::Instance().count)
        SetScroll(scroll + 1);
}

/* the name edit 0x392 changed: the click sound, then the OK button is enabled for a non-empty text, and the chosen name
 * takes the text (the original's std::string assign from the GUI's text) */
void OnNameEdit()
{
    S4R_GuiSound(kSoundClick);
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const char *text = gui->GetText(kDialog, kNameLabel);
    const bool hasText = text[0] != '\0';
    gui->EnableControl(kDialog, kOkButton, hasText);
    game::states::menus::SaveListGlobals::Instance().saveName.Assign(text);
}

/* the OK button 0x390 or the name label 0x392 clicked: with a chosen name, a single player game sends the save event 0x29;
 * a network game sets the send flag 0xE0 of the running CStateGame when its ticks are allowed */
void OnOkButton()
{
    if (game::states::menus::SaveListGlobals::Instance().saveName.len != 0) {
        if (game::states::menus::SaveListGlobals::Instance().isNetGame == 0) {
            SendPlainEvent(kEventSaveRequest);
        } else {
            game::states::game::CStateGame *const game = game::states::game::CStateGame::Current();
            if (game != nullptr && game->TicksAllowed())
                game->SendFA8() = 1;
        }
    }
    S4R_GuiSound(kSoundClick);
}

/* control 0x391 clicked: with a chosen name, the event 0x2A is sent */
void OnControl391()
{
    if (game::states::menus::SaveListGlobals::Instance().saveName.len != 0)
        SendPlainEvent(kEventSaveNetwork);
    S4R_GuiSound(kSoundClick);
}

/* a click on a control id (wParam low word); ids outside 0x390..0x39E change nothing */
void OnClick(unsigned id)
{
    if (id < kOkButton || id > kScrollDown)
        return;
    const int32_t ctrl = static_cast<int32_t>(id);
    if (ctrl == kOkButton || ctrl == kNameLabel)
        OnOkButton();
    else if (ctrl == kControl391)
        OnControl391();
    else if (ctrl >= kFirstRow && ctrl <= kLastRow)
        S4R_SelectSaveRow(ctrl - kFirstRow);
    else if (ctrl == kScrollUp)
        ScrollUp();
    else if (ctrl == kScrollDown)
        ScrollDown();
}

/* the tooltip of the text id lParam (-1: the empty text), plain or ext */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == -1)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

} // namespace

/* 0x55E880 (cdecl; the in-game save dialog 0x21). See the file comment. The wheel: the signed high word of wParam, above 0
 * scrolls up and below 0 scrolls down, as the controls 0x39D and 0x39E. */
bool CC_CDECL S4R_InGameSaveDialog_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case GUI_EVENT_OPEN:
        S4R_RefreshInGameSaveDialogBody();
        return true;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(SoundOfWord(static_cast<unsigned>(wParam)));
        return true;
    case kEventNameEdit:
        if ((static_cast<unsigned>(wParam) & 0xFFFF) == static_cast<unsigned>(kNameLabel))
            OnNameEdit();
        return true;
    case GUI_EVENT_CLICK:
        OnClick(static_cast<unsigned>(wParam) & 0xFFFF);
        return true;
    case GUI_EVENT_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case GUI_EVENT_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    case GUI_EVENT_WHEEL: {
        const int16_t delta = static_cast<int16_t>(static_cast<unsigned>(wParam) >> 16);
        if (delta > 0)
            ScrollUp();
        else if (delta < 0)
            ScrollDown();
        return true;
    }
    default:
        return true;
    }
}
