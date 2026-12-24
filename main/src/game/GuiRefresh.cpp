/* game/GuiRefresh.cpp - GUI refresh functions of the game screens (see GuiRefresh.hpp). Free functions: no class is known as their
   owner. The dialogs are guesses from the controls they change: 0x2B and 0x2F for the number labels, 0x32 for the selection list. The
   current dialog (0x7B774C) is CStateMainMenu::CurrentDialog. The GUI engine is GuiEngine2 (IGuiEngine); texts come from CTextManager. */
#include "s4.h"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameType.hpp"
#include "game/CGameSettings.hpp"
#include "game/info/CInfoExchangeInt.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"

using game::states::menus::CStateMainMenu;
using game::states::addons::CStateMDRandomMapParameters;

namespace {

/* the mode of the exchange texts (0x7940E8): set to 1 by CInfoExchangeInt */
int ExchangeMode() { return static_cast<int>(game::info::CInfoExchangeInt::Instance().exchangeFlag); }

/* the selected flag of dialog 0 (0x7B874C, CGameSettings::ChosenAILevel: the name is a guess from the menus): not named, set elsewhere */
int &DialogZeroFlag() { return game::CGameSettings::ChosenAILevel(); }

} /* namespace */

/* 0x52F7C0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). */
void CC_CDECL S4R_RefreshExchangeTexts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int textId = ExchangeMode() == 1 ? 0x9F6 : 0x7B3;
    gui->SetText(0x2B, 0x706, texts->GetText(textId));
    gui->SetText(0x2B, 0x704, texts->GetText(0x58D));
}

/* the dword that the refresh of dialog 0x1D clears; its meaning is not known */
static int &Dialog1DFlag() { return GAME_VAR(int, 0x00A30CB0); }

/* 0x567490 (see the header): the flag 0xA30CB0 is cleared first, as the original does before its test. */
void CC_CDECL S4R_RefreshDialog1D(void)
{
    Dialog1DFlag() = 0;
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (game::CGameType::Current()->IsType3())
        gui->SetControlVisibility(0x1D, 0x4DA, false);
    gui->SelectControl(0x1D, 0x4D8, true);
}

/* 0x530CC0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). */
void CC_CDECL S4R_RefreshDialog0Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0, 0x4B, texts->GetText(0x378));
    gui->SetText(0, 0x4A, texts->GetText(0x74));
    gui->SetControlVisibility(0, 0x4C, false);
    gui->ResetRadioGroup(0, 0x41);
    gui->SelectControl(0, DialogZeroFlag() != 0 ? 0x41 : 0x40, true);
}

/* 0x533530 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). */
void CC_CDECL S4R_RefreshDialog2Edits(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(2, 0x907, texts->GetText(0x7CF));
    gui->SetText(2, 0x8E4, texts->GetText(0x814));
    gui->SetText(2, 0x8E2, texts->GetText(0x836));
    gui->SetText(2, 0x8E3, reinterpret_cast<const char *>(0x00660AA4));
    gui->SetEditProperties(2, 0x908, 0x20, 4);
    gui->SetEditProperties(2, 0x909, 0x20, 0xC);
}

/* 0x53CF10 (cdecl, no arguments; ret 0): the two values as text on the current dialog. One buffer of 0x100 bytes; the second value
   overwrites the first text after its SetText. */
void CC_CDECL S4R_RefreshPlayerTeamLabels(void)
{
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int dialog = CStateMainMenu::CurrentDialog();
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Players());
    gui->SetText(dialog, 0x98B, buf);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Teams());
    gui->SetText(dialog, 0x98F, buf);
}

/* 0x5477D0 (cdecl, no arguments; ret 0): the teams are cut to the players (0x7B7700 = min(teams, players)), then the labels, the enable
   flags and control 0x7E1 (enabled when CurrentDialog == 7, as the listing compares the dialog). */
void CC_CDECL S4R_RefreshRandomMapCounts(void)
{
    if (CStateMDRandomMapParameters::Teams() > CStateMDRandomMapParameters::Players())
        CStateMDRandomMapParameters::Teams() = CStateMDRandomMapParameters::Players();
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Players());
    gui->SetText(CStateMainMenu::CurrentDialog(), 0x7C7, buf);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Teams());
    gui->SetText(CStateMainMenu::CurrentDialog(), 0x7CD, buf);
    const bool cycleA = CStateMDRandomMapParameters::CycleA() != 0;
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7C8, cycleA);
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7C9, cycleA);
    const bool cycleB = game::states::addons::CStateMDRandomMapParameters::CycleB() != 0;
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7CE, cycleB);
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7CF, cycleB);
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7E1, CStateMainMenu::CurrentDialog() == 7);
}

/* 0x54CDD0 (cdecl, two arguments: ctrl and value; ret 0): nothing is kept between calls. The original passes the value's dword with its
   low byte replaced by the visible flag; the callee reads the bool, so only the flag is passed here. */
void CC_CDECL S4R_SetCountText(int ctrl, int value)
{
    char buf[0x100];
    bool visible;
    if (value > 0) {
        if (value < 100)
            winapi::user32::wsprintfA(buf, reinterpret_cast<const char *>(0x0062CC14), value);
        else
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentS(), reinterpret_cast<const char *>(0x00661574));
        visible = true;
    } else {
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentS(), game::GuiStrings::Zero());
        visible = false;
    }
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x2F, ctrl, buf);
    gui->SetControlVisibility(0x2F, ctrl, visible);
}

/* 0x54CE70 (cdecl, no arguments; ret 0): seven signed bytes shown on the controls 0xEA to 0xF0 */
void CC_CDECL S4R_RefreshCountLabels(void)
{
    S4R_SetCountText(0xEA, GAME_VAR(int8_t, 0x00794A19));
    S4R_SetCountText(0xEB, GAME_VAR(int8_t, 0x00794A1D));
    S4R_SetCountText(0xEC, GAME_VAR(int8_t, 0x00794A18));
    S4R_SetCountText(0xED, GAME_VAR(int8_t, 0x00794A1E));
    S4R_SetCountText(0xEE, GAME_VAR(int8_t, 0x00794A1C));
    S4R_SetCountText(0xEF, GAME_VAR(int8_t, 0x00794A1A));
    S4R_SetCountText(0xF0, GAME_VAR(int8_t, 0x00794A1B));
}

/* 0x54B200 (cdecl, no arguments; ret 0): the busy flag 0xA17AA4 is 1 during the loop. The pairs run from 0x794080 (index, flag) while
   the flag address (0x794081 + 2k) is below 0x7940D7: 43 pairs. */
void CC_CDECL S4R_RefreshSelectionFlags(void)
{
    GAME_VAR(uint8_t, 0x00A17AA4) = 1;
    const int8_t *pairs = reinterpret_cast<const int8_t *>(0x00794080);
    for (int k = 0; k < 43; ++k) {
        const int index = pairs[2 * k];
        const bool selected = pairs[2 * k + 1] == 1;
        const int32_t control = reinterpret_cast<const int32_t *>(0x00A17AA8)[index];
        if (control >= 0)
            engine::IGuiEngine::Current()->SelectControl(0x32, control, selected);
    }
    GAME_VAR(uint8_t, 0x00A17AA4) = 0;
}
