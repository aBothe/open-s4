/* game/GuiRefreshDialogs.hpp - GUI refresh functions of the sidebar bars, the eye catcher bar, the goods statistic and the dialogs
   0x35, 0x36, 0x37, 0x2E (GuiEngine2 texts, images, tooltips, sliders and selections). Free functions, as GuiRefresh.hpp: no owner
   class is known for the dialogs. The record owners are the info records of game::info (CAddVehicleBarInfo, CEyeCatcherBarInfo,
   CGoodsStatisticInfo); the tables of the dialogs (0xA17B88, 0xA17E78, 0x600368, 0x600784, 0x794B60, 0xA18158 ...) are guesses from
   their use, see GuiRefreshDialogs.cpp. All are cdecl; the caller pops the arguments. */
#ifndef S4R_GUIREFRESHDIALOGS_HPP
#define S4R_GUIREFRESHDIALOGS_HPP

#include "game/InGameDialogState.hpp"
#include "msvc6.h"

/* 0x54D570 (cdecl, two arguments: the slot index and the blank flag byte; ret 0): the entry slot[index] of the vehicle bar
   (CAddVehicleBarInfo::entries, slot table 0xA17B5C) gives two signed bytes (byte02, byte03) shown as "%u" on dialog 0x33,
   controls 0x102 and 0x103. With a nonzero blank flag both show 0. */
void CC_CDECL S4R_SetBarEntryLabels(int32_t index, bool blank);

/* 0x54D600 (cdecl, two arguments: the control and the value; ret 0): dialog 0x33. A value 1..99 is shown as a number, 100 and more as
   "E", 0 and less as "0"; the control is visible for values above 0. The same text rule as S4R_SetCountText (dialog 0x2F). */
void CC_CDECL S4R_SetBarCountText(int32_t ctrl, int32_t value);

/* 0x54D6A0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). The three vehicle bar entries
   (kind, count) set the labels of S4R_SetBarCountText on dialog 0x33 and the slot table 0xA17B5C; the mode is the byte 0xA17B70. */
void CC_CDECL S4R_RefreshVehicleBarLabels(void);

/* 0x54DFF0 (cdecl, four arguments: value1, value2, ctrl1, ctrl2; ret 0): dialog 0x34. value1 as "%u" on ctrl1; value2 as "+%u" on
   ctrl2, and ctrl2 is visible when value2 is above 0. */
void CC_CDECL S4R_SetRowValueTexts(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2);

/* 0x54E080 (cdecl, two arguments: the entry index and the blank flag byte; ret 0): the three signed flag bytes (+0xC, +0xD, +0xE) of
   CEyeCatcherBarInfo::entries[index] are shown as "%u" on dialog 0x34, controls 0x2BE, 0x2BF and 0x2C0. Blank: all show 0. */
void CC_CDECL S4R_SetEyeCatcherFlagTexts(int32_t index, bool blank);

/* 0x54E140 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist. For each of the twelve eye catcher entries whose
   id is 0x40..0x4B the values (value1, value2) go to S4R_SetRowValueTexts with the pair of controls of that id; other ids are skipped. */
void CC_CDECL S4R_RefreshEyeCatcherTexts(void);

/* 0x54F440 (cdecl, no arguments; ret 0): the nine controls of 0x661578 and the nine of 0x66159C are hidden on dialog 0x35. Then the 42
   rows (key, ctrlA, ctrlB) at 0xA17B88 whose key is the current key (0xA17E50) get: text "" on ctrlA, both controls shown, the images
   and the tooltips of their art record (0x600368, five dwords each) on ctrlB. */
void CC_CDECL S4R_RefreshDialog35Rows(void);

/* 0x54F510 (cdecl, no arguments; ret 0): dialog 0x35, the count texts of the 42 rows of the current key (0xA17E50) on ctrlA, and the
   controls 0x332..0x335 visible by the four key flags (0xA17E28 + 8k) */
void CC_CDECL S4R_RefreshDialog35Counts(void);

/* 0x54FBB0 (cdecl, one argument: the ctrlB value; ret 0): the 1-based index of the first row of the current key (0xA17E50) with that
   ctrlB value, or 0 when there is none. The result is kept in 0xA17E4C. */
void CC_CDECL S4R_SelectDialog35Row(int32_t value);

/* 0x550510 (cdecl, no arguments; ret 0): dialog 0x36, the same shape as S4R_RefreshDialog35Rows: the controls of 0x661620 and 0x661644
   are hidden; the 43 rows at 0xA17E78 with the key of 0xA18130 and ctrlB not -1 show ctrlA and ctrlB, the images and the tooltips.
   No text is set (unlike dialog 0x35). */
void CC_CDECL S4R_RefreshDialog36Rows(void);

/* 0x550A60 (cdecl, one argument: the ctrlB value; plain ret): finds the record of the current key (0xA18130) with that value and
   posts the event 0x1D3 with its 1-based index, then plays GUI sound 2. Nothing when no record matches. */
void CC_CDECL S4R_PostDialog36RowEvent(int32_t value);

/* 0x551290 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist. For the nine controls of 0x600BB0 the state of
   0x794B60 decides: 0 hides; 1, 2 and 3 (and 4) show the control with image 0x163, 0x162 and 0x164. */
void CC_CDECL S4R_RefreshDialog37Images(void);

/* 0x552ED0 (cdecl, no arguments; ret 0): the four sliders 0x6F7, 0x6F8, 0x6F9 and 0x6FB of dialog 0x2E give their positions (negative: 0)
   in 0xA18144..0xA18150 and as "%u%%" on the texts 0x6FF, 0x700, 0x701 and 0x702. The GUI engine is not checked, as the original. */
void CC_CDECL S4R_RefreshDialog2ESliders(void);

/* 0x552FF0 (cdecl, two arguments: the control and the value; ret 0): dialog 0x2E. The same text rule as S4R_SetBarCountText. */
void CC_CDECL S4R_SetValueTextDialog2E(int32_t ctrl, int32_t value);

/* 0x553FA0 (cdecl, no arguments; ret 0): the busy flag 0xA18154 is 1 while the control 0x143 of dialog 0x1B is selected when the goods
   statistic flag (+8 of CGoodsStatisticInfo) is 0, and the 43 pairs (key, value) from +0xC are shown: the value as "%u" on control
   0xA18158[key] of dialog 0x1B. */
void CC_CDECL S4R_RefreshGoodsSelection(void);

/* 0x554030 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the control ids of the
   goods keys are stored in the table 0xA18158 (index = key, 42 keys). */
void CC_CDECL S4R_InitGoodsControlTable(void);

/* 0x554890 (dialog 9), 0x557BD0 (dialog 0xA), 0x555C10 (0xB), 0x55A420 (0xC) and 0x5590C0 (0xD) (cdecl, four arguments: value1, value2,
   ctrl1, ctrl2; ret 0): the same body as S4R_SetRowValueTexts, on the dialog of the name. */
void CC_CDECL S4R_SetRowValueTextsDialog9(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2);
void CC_CDECL S4R_SetRowValueTextsDialog10(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2);
void CC_CDECL S4R_SetRowValueTextsDialog11(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2);
void CC_CDECL S4R_SetRowValueTextsDialog12(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2);
void CC_CDECL S4R_SetRowValueTextsDialog13(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2);

/* 0x554920 (dialog 9), 0x557C60 (0xA), 0x559150 (0xD) and 0x55A4B0 (0xC) (cdecl, no arguments; ret 0): the row records at 0x793FB4 (key,
   value1, value2) of the dialog are shown with S4R_SetRowValueTextsDialogN for their keys; each has its own select control and busy flag. */
void CC_CDECL S4R_RefreshDialog9Rows(void);
void CC_CDECL S4R_RefreshDialog10Rows(void);
void CC_CDECL S4R_RefreshDialog13Rows(void);
void CC_CDECL S4R_RefreshDialog12Rows(void);

/* 0x5546D0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Texts 0x370 on control 0x171 and the
   text pointer 0x7B4400 (or the empty string) on control 0x172, both of dialog 0x23. */
void CC_CDECL S4R_RefreshDialog23Texts(void);

/* 0x55EE80 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). The labels of dialog 1 get "0" and "0%". */
void CC_CDECL S4R_RefreshDialog1Zeros(void);

/* 0x55E5C0 (cdecl, no arguments; ret 0): nothing outside a game (the pointer at 0xA32A04 is NULL). The in-game save dialog 0x21: the
   names of the saves at the scroll position, ten rows, and the enable flags of 0x39D and 0x39E when there are more than ten saves. */
void CC_CDECL S4R_RefreshInGameSaveRows(void);

/* 0x565150 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). The fourteen labels of dialog 0x24
   get their texts from the text table (ids 0x380..0x84C). */
void CC_CDECL S4R_RefreshDialog36Texts(void);

namespace GuiRefreshDialogs {

/* 0x00A17B70 */
inline uint8_t &VehicleBarMode() { return ::game::InGameDialogState::Instance().vehicleBarMode; }

} /* namespace GuiRefreshDialogs */

namespace GuiRefreshDialogs {

/* 0x00A17E4C */
inline int32_t &Dialog35SelectedRow() { return ::game::InGameDialogState::Instance().dialog35SelectedRow; }

} /* namespace GuiRefreshDialogs */

namespace GuiRefreshDialogs {

/* 0x00A17E50 */
inline int32_t &Dialog35Key() { return ::game::InGameDialogState::Instance().dialog35Category; }

} /* namespace GuiRefreshDialogs */

namespace GuiRefreshDialogs {

/* 0x00A18154 */
inline uint8_t &GoodsBusyFlag() { return ::game::InGameDialogState::Instance().goodsBusy; }

} /* namespace GuiRefreshDialogs */

#endif
