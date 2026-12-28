/* GuiHelperThunks.hpp - hook thunks of the GuiEngine2 helpers that the rebuilt event and tooltip code already calls directly:
 * the hit tests and string edits of GuiEventHit (0x188061E0, 0x18806260, 0x18806720, 0x18806800), the slider and edit
 * helpers of GuiEditKeys (0x18806A40, 0x18806AF0, 0x18806BE0, 0x18806DA0, 0x18806EB0, 0x18807060) and the tooltip
 * functions of TooltipDraw (0x18807B50, 0x18807BD0, 0x18808350). Each thunk has the original calling convention and
 * ret size; its body calls the member. The names of the members are those of GuiEventHit.hpp, GuiEditKeys.hpp and
 * GuiTooltipDraw.hpp (the addresses are in their comments). */
#ifndef S4R_GUI_GUIHELPERTHUNKS_HPP
#define S4R_GUI_GUIHELPERTHUNKS_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/TooltipWidget.hpp"

namespace engine::guiengine {

/* 0x188061E0 (cdecl, ret 0) */
bool CC_CDECL S4R_GuiEventHit_FindOpenedDialogAt(int32_t x, int32_t y, GuiDialogRecord **outRecord);
/* 0x18806260 (cdecl, ret 0) */
bool CC_CDECL S4R_GuiEventHit_OwnerMaskHit(int32_t x, int32_t y);
/* 0x18806720 (cdecl, ret 0) */
bool CC_CDECL S4R_GuiEventHit_RemoveCharAt(char *s, int32_t n);
/* 0x18806800 (cdecl, ret 0) */
bool CC_CDECL S4R_GuiEventHit_InsertCharAt(char *s, int32_t maxLen, int32_t n, int32_t c);

/* 0x18806A40 (cdecl, ret 0) */
void CC_CDECL S4R_GuiEditKeys_CopySliderValuesToCharCount(GuiControl *ctrl);
/* 0x18806AF0 (cdecl, ret 0) */
void CC_CDECL S4R_GuiEditKeys_RestoreSliderValuesFromCharCount(GuiControl *ctrl);
/* 0x18806BE0 (cdecl, ret 0) */
void CC_CDECL S4R_GuiEditKeys_ShiftSliderValue(GuiControl *ctrl, int32_t delta);
/* 0x18806DA0 (cdecl, ret 0) */
void CC_CDECL S4R_GuiEditKeys_NormalizeSliderGroup(GuiControl *ctrl);
/* 0x18806EB0 (cdecl, ret 0, bool in al) */
bool CC_CDECL S4R_GuiEditKeys_HasMovableSliderGroup(GuiControl *ctrl);
/* 0x18807060 (cdecl, ret 0, bool in al): the character filter; editFlags is the low byte of the second stack argument */
bool CC_CDECL S4R_GuiEditKeys_IsAcceptedEditChar(int32_t ch, uint8_t editFlags);

/* 0x18807B50 (thiscall, self in ecx, ret 0; returns self in eax) */
TooltipWidget *CC_THISCALL S4R_TooltipDraw_ConstructPlain(TooltipWidget *self);
/* 0x18807BD0 (thiscall, self in ecx, two stack arguments, ret 8; bool in al) */
bool CC_THISCALL S4R_TooltipDraw_ShowAt(TooltipWidget *self, int32_t x, int32_t y);
/* 0x18808350 (thiscall, self in ecx, ret 0; bool in al) */
bool CC_THISCALL S4R_TooltipDraw_RepaintForDialog(TooltipWidget *self);

} /* namespace engine::guiengine */

#endif
