/* game/GuiRefreshOptions.cpp - refresh functions of the in-game options panels (see GuiRefreshOptions.hpp). The GUI engine is
   GuiEngine2 (IGuiEngine); the texts come from CTextManager; the values from the in-game options of CStateGame (SGameOptions).
   The original reads the options of CStateGame::Current() without a null test: the GUI engine only exists in the game. */
#include "msvc6.h"
#include "game/GuiRefreshOptions.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "game/CGameSettings.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the busy flag of dialog 0x26 (0xA30C9C): set while its values are refreshed; the dialog procedures read it (not rebuilt) */

/* the busy flag of dialog 0x25 (0xA30CA8): set while its values are refreshed (not rebuilt) */

/* the busy flag of dialog 0x27 (0xA30CA4): set while the message level checkboxes are refreshed (not rebuilt) */

/* the message level mask of the running game: CStateGame +0x140, the msgLevelMask of SGameOptions (+0xE4 based). The original
   reads it again before every checkbox, so this is read again for each one too. */
int MsgLevelMask() { return ::game::states::game::CStateGame::Current()->Options()->msgLevelMask; }

} /* namespace */

/* 0x5646D0 (see the header) */
void CC_CDECL S4R_RefreshOptionsDialog26Values(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshOptions::OptionsBusyFlag() = 1;
    const ::game::states::game::SGameOptions *const options = ::game::states::game::CStateGame::Current()->Options();
    gui->SelectControl(engine::GuiDialog::Dialog26, ControlWord(GuiButton::GameSettingsExtendedToolTips), options->extendedTooltip != 0);
    gui->SelectControl(engine::GuiDialog::Dialog26, ControlWord(GuiButton::GameSettingsBorderScroll), options->borderScroll != 0);
    gui->SelectControl(engine::GuiDialog::Dialog26, ControlWord(GuiButton::GameSettingsPopupAllMessages), options->popupAllMsgs != 0);
    gui->SetSliderPosition(engine::GuiDialog::Dialog26, 0x47D, options->scrollStep);
    /* the AI level (CGameSettings::ChosenAILevel, 0x7B874C) picks the text of control 0x476 */
    const int textId = game::CGameSettings::ChosenAILevel() == 0 ? 0x379 : 0x37B;
    gui->SetText(engine::GuiDialog::Dialog26, 0x476, resources::CTextManager::Current()->GetText(textId));
    ::GuiRefreshOptions::OptionsBusyFlag() = 0;
}

/* 0x5647C0 (see the header) */
void CC_CDECL S4R_RefreshOptionsDialog26Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(engine::GuiDialog::Dialog26, 0x474, texts->GetText(0x37A));
    gui->SetText(engine::GuiDialog::Dialog26, 0x475, texts->GetText(0x378));
    gui->SetText(engine::GuiDialog::Dialog26, 0x47B, texts->GetText(0x37E));
    gui->SetText(engine::GuiDialog::Dialog26, 0x47F, texts->GetText(0x37F));
    gui->SetText(engine::GuiDialog::Dialog26, 0x475, texts->GetText(0x378));
    const bool borderScroll = ::game::states::game::CStateGame::Current()->Options()->borderScroll != 0;
    gui->EnableControl(engine::GuiDialog::Dialog26, 0x47D, borderScroll);
    gui->EnableControl(engine::GuiDialog::Dialog26, 0x47C, borderScroll);
}

/* 0x5669B0 (see the header) */
void CC_CDECL S4R_RefreshSoundDialog25Values(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshOptions::SoundBusyFlag() = 1;
    const ::game::states::game::SGameOptions *const options = ::game::states::game::CStateGame::Current()->Options();
    gui->SelectControl(engine::GuiDialog::Dialog25, ControlWord(GuiButton::SoundMusic), options->musicEnabled != 0);
    gui->SelectControl(engine::GuiDialog::Dialog25, ControlWord(GuiButton::SoundEffects), options->soundFXEnabled != 0);
    gui->SelectControl(engine::GuiDialog::Dialog25, ControlWord(GuiButton::SoundVoiceChat), options->voiceChatEnabled != 0);
    gui->SetSliderPosition(engine::GuiDialog::Dialog25, 0x4C0, options->musicVolume);
    gui->SetSliderPosition(engine::GuiDialog::Dialog25, 0x4C1, options->soundFXVolume);
    gui->SetSliderPosition(engine::GuiDialog::Dialog25, 0x4C8, options->voiceChatVolume);
    gui->SetSliderPosition(engine::GuiDialog::Dialog25, 0x4CD, options->voiceChatMicro);
    gui->SelectControl(engine::GuiDialog::Dialog25, ControlWord(GuiButton::SoundOwnMusic), options->mp3UserFolder != 0);
    ::GuiRefreshOptions::SoundBusyFlag() = 0;
}

/* 0x566AC0 (see the header) */
void CC_CDECL S4R_RefreshSoundDialog25Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(engine::GuiDialog::Dialog25, 0x4C4, texts->GetText(0x399));
    gui->SetText(engine::GuiDialog::Dialog25, 0x4C5, texts->GetText(0x398));
    gui->SetText(engine::GuiDialog::Dialog25, 0x4C6, texts->GetText(0x39B));
    gui->SetText(engine::GuiDialog::Dialog25, 0x4CF, texts->GetText(0x397));
    gui->SetText(engine::GuiDialog::Dialog25, 0x4D0, texts->GetText(0x39C));
    gui->SetText(engine::GuiDialog::Dialog25, 0x4CE, texts->GetText(0x39A));
}

/* 0x565B60 (see the header): the busy flag is set, then the thirteen checkboxes of dialog 0x27 are selected from the message level
   mask: the low byte is tested with 3 and 5, the second byte with 3, 5, 9, 0x11 and 0x41, and the other checkboxes with the whole
   dword (0x30000, 0x50000, 0x90000, 0x5000000, 0x9000000). Control 0x4B0 (mask 0x3000000) is last; the flag is cleared after it. */
void CC_CDECL S4R_RefreshOptionsDialog27Checks(void)
{
    ::GuiRefreshOptions::MsgLevelBusyFlag() = 1;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterPeriodicSave), (MsgLevelMask() & 0x3) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterNetwork), (MsgLevelMask() & 0x5) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterBattleStarted), ((MsgLevelMask() >> 8) & 0x3) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterUnitLost), ((MsgLevelMask() >> 8) & 0x5) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterLandLost), ((MsgLevelMask() >> 8) & 0x9) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterEnemySighted), ((MsgLevelMask() >> 8) & 0x11) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterBuildingSabotaged), ((MsgLevelMask() >> 8) & 0x41) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterResourcesMissing), (MsgLevelMask() & 0x30000) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterToolsMissing), (MsgLevelMask() & 0x50000) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterOccupyBuilding), (MsgLevelMask() & 0x90000) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterResourcesFound), (MsgLevelMask() & 0x5000000) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterBuildingSite), (MsgLevelMask() & 0x9000000) != 0);
    gui->SelectControl(engine::GuiDialog::Dialog27, ControlWord(GuiButton::MessageFilterThievesSighted), (MsgLevelMask() & 0x3000000) != 0);
    ::GuiRefreshOptions::MsgLevelBusyFlag() = 0;
}

/* 0x565E30 (see the header): nothing when the text manager does not exist (0xA32A3C). Otherwise the fourteen texts of the
   message level checkboxes of dialog 0x27 go to the controls 0x49C .. 0x4A9 and 0x4A3 (the last one, text 0x395). */
void CC_CDECL S4R_RefreshOptionsDialog27Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(engine::GuiDialog::Dialog27, 0x49C, texts->GetText(0x38E));
    gui->SetText(engine::GuiDialog::Dialog27, 0x49D, texts->GetText(0x393));
    gui->SetText(engine::GuiDialog::Dialog27, 0x49E, texts->GetText(0x391));
    gui->SetText(engine::GuiDialog::Dialog27, 0x49F, texts->GetText(0x388));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A0, texts->GetText(0x396));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A1, texts->GetText(0x38D));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A2, texts->GetText(0x38C));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A4, texts->GetText(0x38A));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A5, texts->GetText(0x38F));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A6, texts->GetText(0x390));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A7, texts->GetText(0x392));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A8, texts->GetText(0x394));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A9, texts->GetText(0x30D));
    gui->SetText(engine::GuiDialog::Dialog27, 0x4A3, texts->GetText(0x395));
}
