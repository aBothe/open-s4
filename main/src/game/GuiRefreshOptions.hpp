/* game/GuiRefreshOptions.hpp - refresh functions of the in-game options panels (GuiEngine2 controls of dialog 0x25, the sound
   panel, and dialog 0x26, the game options panel). Free functions: the dialogs are guesses from the controls and the options they
   show, see GuiRefreshOptions.cpp. The values come from CStateGame::Current()->Options() (SGameOptions at +0xE4). */
#ifndef S4R_GUIREFRESHOPTIONS_HPP
#define S4R_GUIREFRESHOPTIONS_HPP

#include "game/InGameDialogState.hpp"
#include "msvc6.h"

/* 0x5646D0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA30C9C is set,
   the controls 0x473 (extended tooltip), 0x47A (border scroll), 0x47E (popup all messages) and the slider 0x47D (scroll step) get the
   options, the text of 0x476 is set (0x379, or 0x37B when the global 0x7B874C is not 0), and the busy flag is cleared. */
void CC_CDECL S4R_RefreshOptionsDialog26Values(void);

/* 0x5647C0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the texts 0x37A, 0x378, 0x37E,
   0x37F and 0x378 (again) on controls 0x474, 0x475, 0x47B, 0x47F and 0x475; controls 0x47D and 0x47C are enabled by the border scroll
   option. The second 0x378 on control 0x475 is in the original. */
void CC_CDECL S4R_RefreshOptionsDialog26Texts(void);

/* 0x5669B0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA30CA8 is set,
   the selections of 0x4C2 (music), 0x4C3 (sound effects), 0x4C9 (voice chat) and 0x4D1 (mp3 user folder) and the sliders 0x4C0 (music
   volume), 0x4C1 (sound volume), 0x4C8 (voice chat volume) and 0x4CD (voice chat microphone) get the options; the flag is cleared. */
void CC_CDECL S4R_RefreshSoundDialog25Values(void);

/* 0x566AC0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the texts 0x399, 0x398, 0x39B,
   0x397, 0x39C and 0x39A go to the controls 0x4C4, 0x4C5, 0x4C6, 0x4CF, 0x4D0 and 0x4CE of dialog 0x25. */
void CC_CDECL S4R_RefreshSoundDialog25Texts(void);

/* 0x565B60 (cdecl, no arguments; ret 0): the busy flag 0xA30CA4 is set and the thirteen checkboxes of dialog 0x27 (controls 0x4AA .. 0x4B6)
   are selected from the message level mask of CStateGame (msgLevelMask, +0x140); the flag is cleared. Free function: the owner is a guess
   (the in-game options of CStateGame), as the other refreshes of this file. */
void CC_CDECL S4R_RefreshOptionsDialog27Checks(void);

/* 0x565E30 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the fourteen texts of the
   message level checkboxes of dialog 0x27 go to the controls 0x49C .. 0x4A9 and 0x4A3. */
void CC_CDECL S4R_RefreshOptionsDialog27Texts(void);

namespace GuiRefreshOptions {

/* 0x00A30C9C */
inline uint8_t &OptionsBusyFlag() { return ::game::InGameDialogState::Instance().optionsBusy; }

} /* namespace GuiRefreshOptions */

namespace GuiRefreshOptions {

/* 0x00A30CA4 */
inline uint8_t &MsgLevelBusyFlag() { return ::game::InGameDialogState::Instance().messageLevelBusy; }

} /* namespace GuiRefreshOptions */

namespace GuiRefreshOptions {

/* 0x00A30CA8 */
inline uint8_t &SoundBusyFlag() { return ::game::InGameDialogState::Instance().soundBusy; }

} /* namespace GuiRefreshOptions */

#endif
