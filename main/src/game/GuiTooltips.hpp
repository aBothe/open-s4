/* game/GuiTooltips.hpp - the tooltip procedures of the GUI event handlers: a text id is looked up in CTextManager and shown as the plain
   tooltip (SetTooltip) or the ext tooltip (SetTooltipExt). Free functions: the original code belongs to no class that is known. */
#ifndef S4R_GUITOOLTIPS_HPP
#define S4R_GUITOOLTIPS_HPP

#include "msvc6.h"

/* shows the text of the id on the plain tooltip (ext = false) or the ext tooltip (ext = true). The id -1 gives the empty text (0x6829C4).
   The text comes from CTextManager (vtable slot 1), as the original; no null check of the text manager. */
void SetTooltipText(int32_t textId, bool ext);

/* the shared body of the dialog procedures that refresh on event 0 and show tooltips (see the .cpp) */
bool RefreshingDialogProc(int32_t event, int32_t ctrl, int32_t param, void (*refresh)());

bool CC_CDECL S4R_DialogProc_554560(int32_t event, int32_t ctrl, int32_t param); /* 0x554560 */
bool CC_CDECL S4R_DialogProc_554720(int32_t event, int32_t ctrl, int32_t param); /* 0x554720 (dialog 0x23) */
bool CC_CDECL S4R_DialogProc_55F170(int32_t event, int32_t ctrl, int32_t param); /* 0x55F170 (dialog 1) */

bool CC_CDECL S4R_DialogProc_540B80(int32_t event, int32_t ctrl, int32_t param); /* 0x540B80 */

#endif
