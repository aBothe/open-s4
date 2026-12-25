/* GuiEventProc_Mouse.cpp - GuiEventProc::OnLeftButtonDown (0x1880530D) and GuiEventProc::OnTick (0x18805170) of the event
 * procedure 0x18804B60 of GuiEngine2.dll, written from the listing. The code runs from the case entry to the shared end
 * (0x18805EDF = the redraw tail, 0x18805EF8 = return with handled). The original's jumps to 0x18805797 (the plain tooltip
 * hide, a tail of OnRightButtonDown's code) are inlined in OnTick. Calls to unrebuilt functions go through `TODO wire` casts. */
#include "engine/guiengine/GuiEngineConstants.hpp"
#include "engine/guiengine/GuiTooltipDraw.hpp"

#include <stddef.h>
#include <stdint.h>
#include <windows.h>
#include "msvc6.h"
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/GuiEventProc_Mouse.hpp"
#include "engine/guiengine/GuiEventHit.hpp"
#include "engine/guiengine/GuiEditKeys.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/TooltipWidget.hpp"

namespace engine::guiengine {

namespace {

/* the dialog record of a dialog index (the set base + the dword offset at base + 0x10 + index * 4) */
GuiDialogRecord *DialogRecordOf(uint8_t dialogIndex)
{
    uint8_t *base = GuiSetBase;
    uint32_t offset = *reinterpret_cast<uint32_t *>(base + dialogIndex * 4u + 0x10u);
    return reinterpret_cast<GuiDialogRecord *>(base + offset);
}

/* DialogProcTable[record->id](event, (flags << 16) + id, param), as the original does it for a control (cdecl, the
 * original calls the entry without a null check) */
void NotifyDialog(GuiControl *ctrl, int32_t event, int32_t param)
{
    GuiDialogRecord *record = DialogRecordOf(ctrl->dialogIndex);
    int32_t packed = int32_t((uint32_t(ctrl->flags) << 16) + ctrl->id);
    DialogProcTable[record->id](event, packed, param);
}

/* the modifier bits of the event's low byte (wParam): bit 3 -> 0x10001, bit 2 -> or 0x10004 */
int32_t Modifiers(uint32_t wParam)
{
    int32_t mods = 0;
    if (wParam & 0x08u) {
        mods = 0x10001;
    }
    if (wParam & 0x04u) {
        mods |= 0x10004;
    }
    return mods;
}

/* (int)(100.0 / range * delta + 0.5), truncated, as the original's x87 code and _ftol (0x18808670) compute it.
 * Constants: kHundred, kHalf. range != 0. */
int32_t ScaleSliderValue(int32_t range, int32_t delta)
{
    int32_t out = 0;
    uint16_t cwOld = 0;
    uint16_t cwTrunc = 0;
    /* AT&T syntax: fdivrs with a memory operand is the Intel fdivr m32fp of the original (st0 = mem / st0) */
    __asm__ __volatile__(
        "fildl %[range]\n\t"
        "fdivrs %[hundred]\n\t"
        "fildl %[delta]\n\t"
        "fmulp %%st, %%st(1)\n\t"
        "fadds %[half]\n\t"
        "fnstcw %[cwOld]\n\t"
        "movzwl %[cwOld], %%eax\n\t"
        "orl $0x0c00, %%eax\n\t"
        "movw %%ax, %[cwTrunc]\n\t"
        "fldcw %[cwTrunc]\n\t"
        "fistpl %[out]\n\t"
        "fldcw %[cwOld]\n\t"
        : [out] "=m"(out), [cwOld] "=m"(cwOld), [cwTrunc] "=m"(cwTrunc)
        : [range] "m"(range), [delta] "m"(delta), [hundred] "m"(kHundred), [half] "m"(kHalf)
        : "eax", "st", "st(1)", "memory", "cc");
    return out;
}

/* Case 7 slider part (0x188053A6..0x1880551D). The control found by FindControlAt is `ctrl` (kind 0x10); the knob after it
 * is `cur` (ctrl + 1). Returns false when the original leaves through 0x18805EF8 (return, no redraw), true when it
 * continues at 0x1880551D (the owner dispatch). The original's trace branch at 0x188053C0 (control kind != 0x10) is never
 * taken: the caller checks the kind first. */
bool SliderUpdate(GuiControl *ctrl, const GuiEventStruct &event, GuiEventState &state)
{
    GuiControl *cur = ctrl + 1;
    if (cur->type != 7 && cur->type != 8) {
        return false;
    }

    GuiDialogRecord *record = DialogRecordOf(cur->dialogIndex);
    int32_t dialogLeft = int32_t(record->x);
    int32_t minX = int32_t(ctrl->x) + dialogLeft;
    int32_t maxX = int32_t(ctrl->w) - int32_t(cur->w) + int32_t(ctrl->x) + dialogLeft;

    /* the mouse x (low word of lParam), clamped to minX..maxX (signed compares) */
    int32_t x = int32_t(event.lParam & 0xFFFFu);
    if (x < minX) {
        x = minX;
    }
    if (x > maxX) {
        x = maxX;
    }
    if (int32_t(cur->x) == x) {
        return true;
    }

    int32_t range = maxX - minX;
    int32_t val = 0;
    if (range != 0) {
        val = ScaleSliderValue(range, x - minX);
    }

    /* the knob's x is stored relative to the dialog (the low word of x - dialogLeft) */
    cur->x = uint16_t(uint32_t(x - dialogLeft));
    cur->value = int8_t(val);

    if (cur->type == 8) {
        GuiEditKeys::RestoreSliderValuesFromCharCount(cur);
        GuiEditKeys::ShiftSliderValue(cur, int32_t(cur->charCount) - val);
        GuiEditKeys::NormalizeSliderGroup(cur);
        val = int8_t(cur->value);
    }

    ctrl->dirty = 1;
    cur->dirty = 1;
    state.redraw = 1;
    NotifyDialog(cur, 2, val);
    NotifyDialog(cur, 3, val);
    return true;
}

/* Case 7 owner dispatch (0x1880551D): the kind of the tooltip owner (CachedControls[0]) selects the action */
void OwnerDispatch(const GuiEventStruct &event, GuiEventState &state)
{
    GuiControl *owner = CachedControls[0];
    if (owner == nullptr) {
        return;
    }
    uint32_t kind = owner->type;
    if (kind > 0x13) {
        return;
    }

    switch (kind) {
    case 0:
    case 13:
    case 19:    /* 0x1880554D: select (flag 1) when it is not selected, then the focus */
        if ((owner->flags & 0x01) == 0) {
            state.redraw = uint8_t(state.redraw | (owner->SetFlag(0x01, true) ? 1 : 0));
            CachedControls[1] = owner;
        }
        break;

    case 1:     /* 0x188055E6: toggles the selected flag, then notifies event 3 */
        state.redraw = uint8_t(state.redraw | (owner->SetFlag(0x01, (owner->flags & 0x01) == 0) ? 1 : 0));
        NotifyDialog(owner, 3, Modifiers(event.wParam));
        break;

    case 2:
    case 3:     /* 0x188055CE: radio selection */
        state.redraw = uint8_t(state.redraw | (owner->SelectRadio() ? 1 : 0));
        break;

    case 7:
    case 8:     /* 0x1880557D: focus change; a knob (kind 8) is copied and set unselected */
        if (owner == CachedControls[1]) {
            break;
        }
        if (kind == 8) {
            GuiEditKeys::CopySliderValuesToCharCount(owner);
            owner->SetFlag(0x01, false);
            state.redraw = 1;
            owner->dirty = 1;
            (owner - 1)->dirty = 1;
        }
        CachedControls[1] = owner;
        break;

    case 17:
    case 18:    /* 0x1880565E: select as kind 0, then the owner deadline and event 3 */
        if ((owner->flags & 0x01) == 0) {
            state.redraw = uint8_t(state.redraw | (owner->SetFlag(0x01, true) ? 1 : 0));
        }
        CachedControls[3] = owner;
        OwnerDeadline = GetTickCount() + 300;
        NotifyDialog(owner, 3, Modifiers(event.wParam));
        break;

    default:    /* 4, 5, 6, 9..12, 14..16: nothing */
        break;
    }

}

/* Case 7 (0x1880530D): the owner hit, the plain tooltip release, the control hit and the slider or owner update */
void OnLeftButtonDownBody(GuiEventStruct &event, GuiEventState &state)
{
    int32_t x = int32_t(event.lParam & 0xFFFFu);
    int32_t y = int32_t(event.lParam >> 16);
    if (!GuiEventHit::OwnerMaskHit(x, y)) {
        return;
    }
    state.handled = 1;

    LastHitTick = GetTickCount();
    if (PlainTooltip.hasSurface != 0) {
        PlainTooltip.ReleaseSurface();
        PlainTooltip.suppressed = 1;
    }

    GuiControl *ctrl = nullptr;
    int32_t slot = 0;
    int32_t index = 0;
    bool found = GuiEventHit::FindControlAt(x, y, &ctrl, &slot, &index);
    if (found && ctrl->type == 0x10) {
        if (!SliderUpdate(ctrl, event, state)) {
            return;
        }
    }
    OwnerDispatch(event, state);
}

/* Case 21 (0x18805170): the owner 3 notify, the ext tooltip release, the edit caret countdown, the plain tooltip
 * show / hide timing on the tooltip owner */
void OnTickBody(GuiEventStruct &event, GuiEventState &state)
{
    /* 0x18805170..0x188051DB: the owner 3 (CachedControls[3]) gets event 3 once its deadline has passed */
    GuiControl *owner3 = CachedControls[3];
    if (owner3 != nullptr && GetTickCount() > OwnerDeadline) {
        NotifyDialog(owner3, 3, Modifiers(event.wParam));
    }

    /* 0x188051DB..0x18805202: the ext tooltip is released once its deadline has passed and it has a surface */
    if (GetTickCount() > ExtTooltipTimer && ExtTooltip.hasSurface != 0) {
        ExtTooltip.ReleaseSurface();
        ExtTooltipTimer = 0xFFFFFFFFu;
    }

    /* 0x18805202..0x18805240: the caret countdown; at zero the edit control's 0x80 flag is toggled */
    int32_t caret = --EditCaretState;
    if (caret < 0) {
        EditCaretState = 3;
        GuiControl *edit = EditControl;
        if (edit != nullptr) {
            /* an assignment, not an or: the original stores the result into the redraw byte */
            state.redraw = edit->SetFlag(0x80, (edit->flags & 0x80) == 0) ? 1 : 0;
        }
    }

    /* 0x18805240: no tooltip owner: nothing else */
    GuiControl *owner = CachedControls[0];
    if (owner == nullptr) {
        return;
    }

    /* 0x18805255..0x18805271: the hover is still inside the window (the first check) and the delay has not passed.
     * Otherwise the plain tooltip branch at 0x18805271 runs. */
    bool toL2E5 = false;
    if (GetTickCount() <= LastHitTick + 0x2BCu) {
        toL2E5 = GetTickCount() >= PlainTooltipTimer + 0x190u;
    }

    bool surface = PlainTooltip.hasSurface != 0;
    if (toL2E5) {
        /* 0x188052E5: without a surface nothing more happens */
        if (!surface) {
            return;
        }
    } else if (!surface) {
        /* 0x18805281: suppressed -> 0x188052E5 (no surface, so nothing); else show the plain tooltip */
        if (!PlainTooltip.suppressed) {
            NotifyDialog(owner, 8, int32_t(int16_t(owner->tooltipId)));
            TooltipDraw::ShowAt(&PlainTooltip, int32_t(event.lParam & 0xFFFFu), int32_t(event.lParam >> 16));
            TooltipShownTick = GetTickCount();
        }
        return;
    }

    /* 0x188052F2: the shown plain tooltip is hidden 8000 ms after it was shown */
    if (GetTickCount() > TooltipShownTick + 0x1F40u) {
        PlainTooltip.ReleaseSurface();
        PlainTooltip.suppressed = 1;
    }
}

} /* namespace */

void GuiEventProc::OnLeftButtonDown(GuiEventStruct &event, GuiEventState &state)
{
    OnLeftButtonDownBody(event, state);
}

void GuiEventProc::OnTick(GuiEventStruct &event, GuiEventState &state)
{
    OnTickBody(event, state);
}

} /* namespace engine::guiengine */
