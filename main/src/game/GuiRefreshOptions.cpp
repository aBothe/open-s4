/* game/GuiRefreshOptions.cpp - refresh functions of the in-game options panels (see GuiRefreshOptions.hpp). The GUI engine is
   GuiEngine2 (IGuiEngine); the texts come from CTextManager; the values from the in-game options of CStateGame (SGameOptions).
   The original reads the options of CStateGame::Current() without a null test: the GUI engine only exists in the game. */
#include "s4.h"
#include "game/GuiRefreshOptions.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "game/CGameSettings.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the busy flag of dialog 0x26 (0xA30C9C): set while its values are refreshed; the dialog procedures read it (not rebuilt) */
uint8_t &OptionsBusyFlag() { return GAME_VAR(uint8_t, 0x00A30C9C); }

/* the busy flag of dialog 0x25 (0xA30CA8): set while its values are refreshed (not rebuilt) */
uint8_t &SoundBusyFlag() { return GAME_VAR(uint8_t, 0x00A30CA8); }

/* the global 0x7B874C (CGameSettings::ChosenAILevel, the name is a guess; GuiRefresh.cpp calls it the selected flag of dialog 0); here it picks the text of control 0x476 */
int OptionsTextFlag() { return game::CGameSettings::ChosenAILevel(); }

} /* namespace */

/* 0x5646D0 (see the header) */
void CC_CDECL S4R_RefreshOptionsDialog26Values(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    OptionsBusyFlag() = 1;
    const ::game::states::game::SGameOptions *const options = ::game::states::game::CStateGame::Current()->Options();
    gui->SelectControl(0x26, 0x473, options->extendedTooltip != 0);
    gui->SelectControl(0x26, 0x47A, options->borderScroll != 0);
    gui->SelectControl(0x26, 0x47E, options->popupAllMsgs != 0);
    gui->SetSliderPosition(0x26, 0x47D, options->scrollStep);
    const int textId = OptionsTextFlag() == 0 ? 0x379 : 0x37B;
    gui->SetText(0x26, 0x476, resources::CTextManager::Current()->GetText(textId));
    OptionsBusyFlag() = 0;
}

/* 0x5647C0 (see the header) */
void CC_CDECL S4R_RefreshOptionsDialog26Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x26, 0x474, texts->GetText(0x37A));
    gui->SetText(0x26, 0x475, texts->GetText(0x378));
    gui->SetText(0x26, 0x47B, texts->GetText(0x37E));
    gui->SetText(0x26, 0x47F, texts->GetText(0x37F));
    gui->SetText(0x26, 0x475, texts->GetText(0x378));
    const bool borderScroll = ::game::states::game::CStateGame::Current()->Options()->borderScroll != 0;
    gui->EnableControl(0x26, 0x47D, borderScroll);
    gui->EnableControl(0x26, 0x47C, borderScroll);
}

/* 0x5669B0 (see the header) */
void CC_CDECL S4R_RefreshSoundDialog25Values(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    SoundBusyFlag() = 1;
    const ::game::states::game::SGameOptions *const options = ::game::states::game::CStateGame::Current()->Options();
    gui->SelectControl(0x25, 0x4C2, options->musicEnabled != 0);
    gui->SelectControl(0x25, 0x4C3, options->soundFXEnabled != 0);
    gui->SelectControl(0x25, 0x4C9, options->voiceChatEnabled != 0);
    gui->SetSliderPosition(0x25, 0x4C0, options->musicVolume);
    gui->SetSliderPosition(0x25, 0x4C1, options->soundFXVolume);
    gui->SetSliderPosition(0x25, 0x4C8, options->voiceChatVolume);
    gui->SetSliderPosition(0x25, 0x4CD, options->voiceChatMicro);
    gui->SelectControl(0x25, 0x4D1, options->mp3UserFolder != 0);
    SoundBusyFlag() = 0;
}

/* 0x566AC0 (see the header) */
void CC_CDECL S4R_RefreshSoundDialog25Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x25, 0x4C4, texts->GetText(0x399));
    gui->SetText(0x25, 0x4C5, texts->GetText(0x398));
    gui->SetText(0x25, 0x4C6, texts->GetText(0x39B));
    gui->SetText(0x25, 0x4CF, texts->GetText(0x397));
    gui->SetText(0x25, 0x4D0, texts->GetText(0x39C));
    gui->SetText(0x25, 0x4CE, texts->GetText(0x39A));
}
