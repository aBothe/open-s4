/* GuiHelperThunks.cpp - the hook thunks declared in GuiHelperThunks.hpp. Each one calls the rebuilt member with the
 * original's arguments and keeps the return value (al or eax) of the original. */
#include "engine/guiengine/GuiHelperThunks.hpp"
#include "engine/guiengine/GuiEventHit.hpp"
#include "engine/guiengine/GuiEditKeys.hpp"
#include "engine/guiengine/GuiTooltipDraw.hpp"

namespace engine::guiengine {

bool CC_CDECL S4R_GuiEventHit_FindOpenedDialogAt(int32_t x, int32_t y, GuiDialogRecord **outRecord)
{
    bool found = GuiEventHit::FindOpenedDialogAt(x, y, outRecord);
    S4R_NO_TAIL_JUMP();
    return found;
}

bool CC_CDECL S4R_GuiEventHit_OwnerMaskHit(int32_t x, int32_t y)
{
    bool hit = GuiEventHit::OwnerMaskHit(x, y);
    S4R_NO_TAIL_JUMP();
    return hit;
}

bool CC_CDECL S4R_GuiEventHit_RemoveCharAt(char *s, int32_t n)
{
    bool done = GuiEventHit::RemoveCharAt(s, n);
    S4R_NO_TAIL_JUMP();
    return done;
}

bool CC_CDECL S4R_GuiEventHit_InsertCharAt(char *s, int32_t maxLen, int32_t n, int32_t c)
{
    bool done = GuiEventHit::InsertCharAt(s, maxLen, n, c);
    S4R_NO_TAIL_JUMP();
    return done;
}

void CC_CDECL S4R_GuiEditKeys_CopySliderValuesToCharCount(GuiControl *ctrl)
{
    GuiEditKeys::CopySliderValuesToCharCount(ctrl);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_GuiEditKeys_RestoreSliderValuesFromCharCount(GuiControl *ctrl)
{
    GuiEditKeys::RestoreSliderValuesFromCharCount(ctrl);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_GuiEditKeys_ShiftSliderValue(GuiControl *ctrl, int32_t delta)
{
    GuiEditKeys::ShiftSliderValue(ctrl, delta);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_GuiEditKeys_NormalizeSliderGroup(GuiControl *ctrl)
{
    GuiEditKeys::NormalizeSliderGroup(ctrl);
    S4R_NO_TAIL_JUMP();
}

bool CC_CDECL S4R_GuiEditKeys_HasMovableSliderGroup(GuiControl *ctrl)
{
    bool movable = GuiEditKeys::HasMovableSliderGroup(ctrl);
    S4R_NO_TAIL_JUMP();
    return movable;
}

bool CC_CDECL S4R_GuiEditKeys_IsAcceptedEditChar(int32_t ch, uint8_t editFlags)
{
    bool accepted = GuiEditKeys::IsAcceptedEditChar(ch, editFlags);
    S4R_NO_TAIL_JUMP();
    return accepted;
}

TooltipWidget *CC_THISCALL S4R_TooltipDraw_ConstructPlain(TooltipWidget *self)
{
    TooltipWidget *constructed = TooltipDraw::ConstructPlain(self);
    S4R_NO_TAIL_JUMP();
    return constructed;
}

bool CC_THISCALL S4R_TooltipDraw_ShowAt(TooltipWidget *self, int32_t x, int32_t y)
{
    bool shown = TooltipDraw::ShowAt(self, x, y);
    S4R_NO_TAIL_JUMP();
    return shown;
}

bool CC_THISCALL S4R_TooltipDraw_RepaintForDialog(TooltipWidget *self)
{
    bool repainted = TooltipDraw::RepaintForDialog(self);
    S4R_NO_TAIL_JUMP();
    return repainted;
}

} /* namespace engine::guiengine */
