/* game/GuiRefresh.hpp - GUI refresh functions of the game screens (GuiEngine2 texts, visibility and selection). These are free
   functions: the original code belongs to no class that is known. The owners are guesses from the dialogs and globals they use,
   see GuiRefresh.cpp. All are cdecl without arguments except SetCountText. */
#ifndef S4R_GUIREFRESH_HPP
#define S4R_GUIREFRESH_HPP

#include "game/LobbyScreenState.hpp"
#include "game/InGameDialogState.hpp"
#include "game/info/CSettlerProductionInfo.hpp"
#include "msvc6.h"
#include "game/GuiPercentRow.hpp"

/* 0x52F7C0 (cdecl, no arguments; ret 0): text 0x9F6 (mode 1) or 0x7B3 (other modes) on dialog 0x2B, control 0x706; text 0x58D on control 0x704 */
void CC_CDECL S4R_RefreshExchangeTexts(void);

/* 0x530CC0 (cdecl, no arguments; ret 0): texts 0x378 and 0x74 on dialog 0, controls 0x4B and 0x4A; control 0x4C hidden; radio group 0x41 reset;
   control 0x41 selected when the global 0x7B874C is not 0, else control 0x40 */
void CC_CDECL S4R_RefreshDialog0Texts(void);

/* 0x52F270 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise text 0x377 on dialog 0x28, control 0x6D9 */
void CC_CDECL S4R_RefreshDialog28Text(void);

/* 0x567490 (cdecl, no arguments; ret 0): clears the global 0xA30CB0 (not named); then nothing when the text manager does not exist
   (0xA32A3C). Otherwise control 0x4DA of dialog 0x1D is hidden when CGameType::IsType3, and control 0x4D8 is selected */
void CC_CDECL S4R_RefreshDialog1D(void);

/* 0x567960 (cdecl, eight stack arguments; ret 0): one row of dialog 0x1E: value1 ("%u") on ctrl1; then, for each control that is
   not -1: value2 ("+%d", "%d" when negative) on ctrl2, value3 and value4 ("%d") on ctrl3 and ctrl4 */
void CC_CDECL S4R_SetDialog1ERow(int ctrl1, int value1, int ctrl2, int value2, int ctrl3, int value3, int ctrl4, int value4);

/* 0x567A40 (cdecl, no arguments; ret 0): dialog 0x1E: the enable flag (0x7941A4) of controls 0x4F4 to 0x4F8, the value 0x7941A0 on
   0x4EE, then the rows of the six records at 0x794110 by their kind, with the image of the row's button by its flag */
void CC_CDECL S4R_RefreshDialog1ERows(void);

/* 0x533530 (cdecl, no arguments; ret 0): texts 0x7CF, 0x814 and 0x836 on dialog 2 (controls 0x907, 0x8E4, 0x8E2), the literal 0x660AA4 on
   control 0x8E3, and the edit properties of controls 0x908 (0x20, 4) and 0x909 (0x20, 0xC) */
void CC_CDECL S4R_RefreshDialog2Edits(void);

/* 0x53CF10 (cdecl, no arguments; ret 0): the value of the players (0x7B76FC) and of the teams (0x7B7700) as text on the current dialog
   (0x7B774C) at controls 0x98B and 0x98F */
void CC_CDECL S4R_RefreshPlayerTeamLabels(void);

/* 0x5477D0 (cdecl, no arguments; ret 0): the teams are cut to the players when more; the labels of the players and teams on the current
   dialog (0x7C7, 0x7CD); the enable flags of controls 0x7C8 and 0x7C9 (global 0x7B7726) and 0x7CE and 0x7CF (0x7B7727); and control 0x7E1
   enabled when the current dialog is 7 (as the original compares the dialog, not the players) */
void CC_CDECL S4R_RefreshRandomMapCounts(void);

/* 0x54CDD0 (cdecl, two arguments: the control and the value; ret 0): on dialog 0x2F. A value 1..99 is shown as a number, 100 and more as
   the text 0x661574 in the format 0x654EDC, 0 and less as the text 0x661570. The control is visible for values above 0. */
void CC_CDECL S4R_SetCountText(int ctrl, int value);

/* 0x54CE70 (cdecl, no arguments; ret 0): seven signed bytes (0x794A19, 0x794A1D, 0x794A18, 0x794A1E, 0x794A1C, 0x794A1A, 0x794A1B) shown with
   S4R_SetCountText on the controls 0xEA to 0xF0 */
void CC_CDECL S4R_RefreshCountLabels(void);

/* 0x54A790 (cdecl, no arguments; ret 0): dialog 0x30, three rows of three signed counts (0x7940F8, 0x7940FB, 0x7940FE per row) on the
   controls named in the tables at 0x5FFB54, 0x5FFB6C and 0x5FFB84, then the count 0x794101 on control 0x9F and the number 0x794104 on 0xA7 */
void CC_CDECL S4R_RefreshDialog30Counts(void);

/* 0x54B200 (cdecl, no arguments; ret 0): the busy flag 0xA17AA4 is set while 43 pairs (index byte, flag byte) at 0x794080 are applied on
   dialog 0x32: the control is the value at 0xA17AA8[index] when that is not negative, selected when the flag byte is 1 */
void CC_CDECL S4R_RefreshSelectionFlags(void);

/* 0x53BFA0 (cdecl, three stack arguments: control, kind, flag; ret 0): the font template of the control on dialog 6, chosen by kind and flag
   (see GuiRefresh.cpp) */
void CC_CDECL S4R_SetControlFontByKind(int32_t control, int32_t kind, int32_t flag);

/* 0x568260 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA30CBC is set,
   control 0x546 of dialog 0x1F is selected when the byte 0x794870 is 0, the 36 slots at 0x794890 with a non-zero flag show their values
   on the controls of table 0x602894, then the values 0x794880, 0x794884, 0x79488C, 0x794874 and "(%u/%u)" of 0x794878 and 0x79487C go to
   the controls 0x551, 0x552, 0x54D, 0x54B and 0x54C; the flag is cleared. Free function: the owner of dialog 0x1F is not known. */
void CC_CDECL S4R_RefreshDialog1FValues(void);

/* 0x539320 (cdecl, one argument: the player; ret 0): clears the slots of m_21c whose m_1a0 flag is set (to -1), then shows the player's
   number on its slot label (dialog 0x7B76BC, control from the table at 0x5FDD30, font 1 or 0x12) and, for a valid slot, the slot's number
   on the slot's label. The owner is a guess (the settings' slots and a label table); the names are guesses. */
void CC_CDECL S4R_RefreshSlotNumbers(int32_t player);

/* 0x52D090 (cdecl, three arguments; ret 0): the row on dialog 0x2D; a shown row clears the byte 0xA09500 unless the text control
   is 0x5A2. 0x52DAF0: the same row on dialog 0x2C, without the flag. */
void CC_CDECL S4R_RefreshPercentRow2D(game::GuiPercentRow *row, int32_t textCtrl, int32_t sliderCtrl);
void CC_CDECL S4R_RefreshPercentRow2C(game::GuiPercentRow *row, int32_t textCtrl, int32_t sliderCtrl);

/* 0x52DBB0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the five rows at 0x794558 are
   drawn on dialog 0x2C with S4R_RefreshPercentRow2C, each with its text and slider control. */
void CC_CDECL S4R_RefreshDialog2CRows(void);

/* the pending select flag, byte 0xA094F1: set elsewhere to ask for one selection after a refresh. Each refresh that reads it selects
   its own control (dialog 0x13: 0x472, dialog 0x18: 0x565, dialog 0x28: 0x6E1, the barracks panel: 0x158), then clears the flag. */
inline uint8_t &PendingSelectFlag() { return GAME_VAR(uint8_t, 0x00A094F1u); }

namespace GuiRefresh {

/* 0x00A17AA4 */
inline uint8_t &SelectionBusyFlag() { return ::game::InGameDialogState::Instance().selectionBusy; }

} /* namespace GuiRefresh */

namespace GuiRefresh {

/* 0x00A30CBC */
inline uint8_t &Dialog1FBusyFlag() { return ::game::InGameDialogState::Instance().dialog1FBusy; }

} /* namespace GuiRefresh */

namespace GuiRefresh {

/* 0x007B76BC */
inline int32_t &SettingsPageDialog() { return ::game::LobbyScreenState::Instance().settingsPageDialog; }

} /* namespace GuiRefresh */


namespace GuiRefresh {

/* 0x007941A4: 1 while the buttons of the dialog 0x1E are enabled */
inline uint8_t &Dialog1EButtonsEnabledByte() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerProductionInfo::s_instance) + 0x9Cu)); }

} /* namespace GuiRefresh */

#endif
