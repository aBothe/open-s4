/* game/GuiRefreshUnits.hpp - GUI refresh functions of the in-game panels 0x28 and 0x2A (GuiEngine2 texts, visibility, enabling and
   selection). Free functions, as GuiRefreshDialogs.hpp: no owner class is known. The data are the global records of the original
   (the ferry load info of game::info::CFerryLoadInfo, the row records at 0x794060 and the pending select flag PendingSelectFlag, 0xA094F1). All are cdecl without
   arguments; the caller pops nothing. */
#ifndef S4R_GUIREFRESHUNITS_HPP
#define S4R_GUIREFRESHUNITS_HPP

#include "msvc6.h"

/* 0x528650 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the text of text id 0x507
   (CTextManager::GetText, no null check, as the original) goes to control 0x2CB of dialog 0x2A, and the twelve values of
   CFerryLoadInfo are shown as "%u" in three loops: values 0..4 on the controls of the table 0x5F9EF0, values 5..9 on the table 0x5F9EC8,
   values 10 and 11 on the table 0x5F9F18 (the control of each value is the first dword of its 8-byte table entry). */
void CC_CDECL S4R_RefreshDialog2ALabels(void);

/* 0x52F130 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Controls 0x6E2, 0x6E3 and 0x6E4 of
   dialog 0x28 are disabled; then the three row records at 0x794060 (kind, value) of kinds 1, 2 and 4 are shown: a value above 0 enables
   the control 0x6E2 (kind 1), 0x6E3 (kind 2) or 0x6E4 (kind 4); kind 4 also shows control 0x6E5 when the value is 1; the value is shown
   as "%u" on control 0x6DE (kind 1), 0x6DF (kind 2) or 0x6DD (kind 4). Other kinds are skipped. Then control 0x6E1 is selected when the
   pending select flag (PendingSelectFlag, 0xA094F1) is nonzero, and the flag is cleared. */
void CC_CDECL S4R_RefreshDialog28Rows(void);

#endif
