/* GuiEventProc_Clicks.cpp - the cases 9, 10, 8 and 5 of the GuiEngine2 event procedure 0x18804B60 (see GuiEventProc.hpp).
 *   OnRightButtonDown  (type 9,  0x188056B0): a click on a slider track or knob of the tooltip owner.
 *   OnRightButtonUp (type 10, 0x188057AD): a key or hover event; dispatches on the owner's kind, 0x1880580D calls the dialog.
 *   OnLeftButtonUp  (type 8,  0x1880586A): a release; clears the hover mask, drags the focused slider, then falls into OnMouseMove.
 *   OnMouseMove  (type 5,  0x18805A9C): the shared tail (0x18805A9C..0x18805EDF): the drag of a focused slider, the hover
 *                                     and the tooltip updates. OnLeftButtonUp and the type 5 entry both run it.
 * The shared end of the original is GuiEventProc::Proc: 0x18805EDF runs the redraw check (state.redraw) and 0x18805EF8
 * returns state.handled. Every case returns where the original jumps to one of them. The two jumps to 0x18805EF8 that
 * skip the redraw check happen before any redraw is set (redraw is 0 there), so returning here is the same.
 * The cached globals (TooltipOwner, FocusedControl, EditControl, CachedControl(3)) are read again after every call that can
 * change them, as the original does. The x87 scaling is inline asm (see ScaleToTrack); the truncation is fisttp, which is
 * the chopping _ftol of the original. */
#include "engine/guiengine/GuiTooltipDraw.hpp"
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/GuiEventProc_Clicks.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEditKeys.hpp"
#include "engine/guiengine/GuiEventHit.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/TooltipWidget.hpp"

namespace engine::guiengine {

namespace {

/* the trace of the click and hover cases when the record before a slider knob is not a slider track (0x1880B300) */
const char kIllegalSliderArea[] = "GUI ENGINE: Illegal data. Can't find slider area.";

/* the record kinds of a slider track (the record before a knob) and of a knob */
const uint8_t kKindSliderArea = 0x10;
const uint8_t kKindSlider = 8;

/* 0x18805FA8: the path of case 10 by the kind of the tooltip owner (kinds 0..20): 0 = call the dialog (0x1880580D),
 * 1 = leave the procedure (0x18805EF8) */
const uint8_t kCase10Path[21] = {0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0};

/* the flags of the event (wParam): 0x10001 for bit 3, or 0x10004 with bit 2 (the same in 0x1880580D, 0x18805A25, 0x18805904) */
uint32_t EventFlags(const GuiEventStruct &event)
{
    uint32_t flags = 0;
    if (event.wParam & 8)
        flags = 0x10001;
    if (event.wParam & 4)
        flags |= 0x10004;
    return flags;
}

/* the key the dialog procedures get: the flags in the high word, the control id in the low word */
int32_t KeyOf(const GuiControl *c)
{
    return static_cast<int32_t>((static_cast<uint32_t>(c->flags) << 16) + c->id);
}

/* DialogProcTable()[dialog of c](event, KeyOf(c), param). The original calls the entry without a null check. */
void CallDialogProc(const GuiControl *c, int32_t event, int32_t param)
{
    GuiDialogCallback proc = DialogProcTable()[OwnerDialogOf(c)->id];
    proc(event, KeyOf(c), param);
}

/* the record before c in the control array (the slider track of a knob): c - 0x24, so its dirty byte is c - 1 */
GuiControl *ControlBefore(GuiControl *c)
{
    return reinterpret_cast<GuiControl *>(reinterpret_cast<uint8_t *>(c) - sizeof(GuiControl));
}

/* state.redraw |= changed (the original ORs the result of SetFlag into the byte) */
void OrRedraw(GuiEventState &state, bool changed)
{
    state.redraw = static_cast<uint8_t>(state.redraw | (changed ? 1u : 0u));
}

/* the scaled position of a knob on its track: trunc(factor * (100 / range) + 0.5), the x87 code of 0x188059xx and 0x18805BXX:
 *     fild   range
 *     fdivr  [0x18809930]   ; 100.0 / range
 *     fimul  factor
 *     fadd   [0x188091D4]   ; 0.5
 *     call   _ftol          ; chopping truncation: fisttp
 * range must not be zero. */
int32_t ScaleToTrack(int32_t factor, int32_t range)
{
    const float hundred = *reinterpret_cast<const float *>(uintptr_t(0x18809930));
    const float half = *reinterpret_cast<const float *>(uintptr_t(0x188091D4));
    int32_t out;
    /* AT&T mnemonics for the memory forms: fildl = fild m32, fdivrs = fdivr m32, fimull = fimul m32, fadds = fadd m32,
     * fisttpl = fisttp m32 */
    __asm__ volatile(
        "fildl %[range]\n\t"
        "fdivrs %[hundred]\n\t"
        "fimull %[factor]\n\t"
        "fadds %[half]\n\t"
        "fisttpl %[out]\n\t"
        : [out] "=m"(out)
        : [range] "m"(range), [factor] "m"(factor), [hundred] "m"(hundred), [half] "m"(half)
        : "memory");
    return out;
}

/* the slider value of a knob for case 8 (0x18805904..0x18805957): (knob.x - (track.x + dialog.x)) scaled to the track range
 * (track.w - knob.w). Zero when the range is zero. */
int32_t SliderValueOf(const GuiControl *knob, const GuiControl *track, const GuiDialogRecord *dialog)
{
    int32_t range = static_cast<int32_t>(track->w) - static_cast<int32_t>(knob->w);
    if (range == 0)
        return 0;
    int32_t pos = static_cast<int32_t>(knob->x) - (static_cast<int32_t>(track->x) + static_cast<int32_t>(dialog->x));
    return ScaleToTrack(pos, range);
}

/* 0x18808350: the ext tooltip is painted again */
void CallExtTooltipReset(TooltipWidget &tip)
{
    TooltipDraw::RepaintForDialog(&tip);
}

/* 0x18808020: the ext tooltip is shown (the refresh) */
void CallExtTooltipRefresh(TooltipWidget &tip)
{
    TooltipDraw::ShowForDialog(&tip);
}

/* 0x18805DA0..0x18805EDF: the ext tooltip of ctrl (the owner, set by the hover case). The dialog is asked for the tooltip
 * (event 9) first; the ext tooltip flag (the hasSurface byte of the ext tooltip) is read before that call, and it selects
 * the path with the _mbstrlen check of the text. */
void UpdateExtTooltip(GuiControl *ctrl)
{
    const bool extFlag = ExtTooltip().hasSurface != 0; /* 0x18805DC8, before the call */
    CallDialogProc(ctrl, 9, static_cast<int16_t>(ctrl->tooltipId2));
    GuiControl *owner = TooltipOwner();

    if (!extFlag) {
        /* 0x18805E73..0x18805ED5 */
        ExtTooltip().dialogId = static_cast<int32_t>(OwnerDialogOf(owner)->id);
        CallExtTooltipRefresh(ExtTooltip());
        ExtTooltipTimer() = 0xFFFFFFFFu;
        return;
    }
    /* 0x18805DD6..0x18805E43 */
    if (GUI_mbstrlen(ExtTooltip().text) == 0) {
        ExtTooltip().dialogId = -1;
        ExtTooltip().text[0] = 0;
        CallExtTooltipReset(ExtTooltip());
        ExtTooltipTimer() = GetTickCount() + 0x2BC;
        return;
    }
    /* 0x18805E48..0x18805ED5 */
    ExtTooltip().dialogId = static_cast<int32_t>(OwnerDialogOf(owner)->id);
    CallExtTooltipReset(ExtTooltip());
    ExtTooltipTimer() = 0xFFFFFFFFu;
}

/* 0x18805B02..0x18805C52: the focused control is a slider (kind 7 or 8) and the mouse is on it. The position is clamped to
 * the track (the record before it), the value is scaled, the knobs of the group move and the dialog gets the new value (2).
 * Returns false when the original leaves at once: the record before the slider is not a track (the trace, 0x18805EDF). */
bool DragFocusedSlider(const GuiEventStruct &event, GuiEventState &state, GuiControl *focused)
{
    GuiDialogRecord *dialog = OwnerDialogOf(focused);
    GuiControl *track = ControlBefore(focused);
    if (track->type != kKindSliderArea) {
        GUI_BBSupportTracePrintF(0, kIllegalSliderArea);
        return false;
    }

    /* lo: the left end of the range, hi: the right end (the track's x, the dialog's x and the widths) */
    const int32_t dialogX = static_cast<int32_t>(dialog->x);
    const int32_t lo = static_cast<int32_t>(track->x) + dialogX;
    const int32_t hi = lo + (static_cast<int32_t>(track->w) - static_cast<int32_t>(focused->w));

    /* the x of the event, clamped to lo..hi (signed compares) */
    int32_t c = static_cast<int32_t>(event.lParam & 0xFFFF);
    if (c < lo)
        c = lo;
    if (c > hi)
        c = hi;

    /* the knob is already there (0x18805CB0): nothing changes */
    if (static_cast<int32_t>(focused->x) == c)
        return true;

    /* the original keeps the range in the redraw byte as a temporary and sets the redraw byte to 1 further down: the
     * temporary is not kept */
    const int32_t range = hi - lo;
    const int32_t value = range != 0 ? ScaleToTrack(c - lo, range) : 0;

    /* knob.x = c - dialog.x (only the low word is stored), then the value byte of the focused control (eax reloaded) */
    focused->x = static_cast<uint16_t>(c - dialogX);
    FocusedControl()->value = static_cast<int8_t>(value);

    int32_t newValue = value;
    if (FocusedControl()->type == kKindSlider) {
        GuiEditKeys::RestoreSliderValuesFromCharCount(FocusedControl());
        GuiControl *now = FocusedControl();
        int32_t delta = static_cast<int32_t>(now->charCount) - value;
        GuiEditKeys::ShiftSliderValue(now, delta);
        GuiEditKeys::NormalizeSliderGroup(FocusedControl());
        newValue = static_cast<int8_t>(FocusedControl()->value);
    }

    GuiControl *cur = FocusedControl();
    ControlBefore(cur)->dirty = 1;
    cur->dirty = 1;
    state.redraw = 1;
    CallDialogProc(cur, 2, newValue);
    return true;
}

} /* namespace */

/* 0x188056B0 (type 9, the event procedure's jump table entry 3): a click on a slider. The event's (x, y) must be on the
 * owner's rectangle (0x18806260) and the control under the point must be the tooltip owner and not the focused control.
 * When the control is a track (kind 0x10), the knob after it must be a slider (kind 7 or 8), else the procedure leaves with
 * handled = 0. A knob (kind 8) that is selected is deselected (SetFlag 1, off); otherwise it is selected when its group
 * has movable knobs (0x18806EB0). Either way the track of the knob is marked dirty and the redraw is set. Then the
 * procedure's handled flag is 1 and the plain tooltip is released when it is shown. */
void GuiEventProc::OnRightButtonDown(GuiEventStruct &event, GuiEventState &state)
{
    const int32_t x = static_cast<int32_t>(event.lParam & 0xFFFF);
    const int32_t y = static_cast<int32_t>(event.lParam >> 16);
    if (!GuiEventHit::OwnerMaskHit(x, y))
        return;

    GuiControl *ctrl = nullptr;
    int32_t outSlot = 0;
    int32_t outIndex = 0;
    bool found = GuiEventHit::FindControlAt(x, y, &ctrl, &outSlot, &outIndex);

    if (TooltipOwner() == ctrl && FocusedControl() != ctrl) {
        GuiControl *knob = ctrl;
        if (found && ctrl->type == kKindSliderArea) {
            knob = ctrl + 1;
            if (knob->type != 7 && knob->type != kKindSlider)
                return; /* the original leaves with handled = 0 */
        }
        if (knob != nullptr && knob->type == kKindSlider) {
            if (knob->flags & 1) {
                /* 0x18805735..0x18805749 */
                knob->SetFlag(1, false);
                ControlBefore(knob)->dirty = 1;
                state.redraw = 1;
            } else if (GuiEditKeys::HasMovableSliderGroup(knob)) {
                /* 0x1880574F..0x18805771 */
                knob->SetFlag(1, true);
                ControlBefore(knob)->dirty = 1;
                state.redraw = 1;
            }
        }
    }

    /* 0x1880577A */
    state.handled = 1;
    LastTickCount() = GetTickCount();
    if (PlainTooltip().hasSurface != 0) {
        PlainTooltip().ReleaseSurface();
        PlainTooltipReleased() = 1;
    }
}

/* 0x188057AD (type 10): a key or hover event. The point must be on the owner rectangle, or a control must have the focus.
 * The owner's kind selects the path: the dialog procedure is called with (7, key, flags) (0x1880580D), which the original
 * returns from directly with handled still 1 (its redraw is 0 on this path), or the procedure leaves. */
void GuiEventProc::OnRightButtonUp(GuiEventStruct &event, GuiEventState &state)
{
    const int32_t x = static_cast<int32_t>(event.lParam & 0xFFFF);
    const int32_t y = static_cast<int32_t>(event.lParam >> 16);
    const bool hit = GuiEventHit::OwnerMaskHit(x, y);
    if (!hit && FocusedControl() == nullptr)
        return;

    state.handled = 1;
    LastTickCount() = GetTickCount();

    GuiControl *owner = TooltipOwner();
    if (owner == nullptr || owner->type > 0x14)
        return;
    if (kCase10Path[owner->type] != 0)
        return;

    /* 0x1880580D..0x18805867: the original returns the handled byte (1 here) from the dialog call's frame */
    CallDialogProc(owner, 7, static_cast<int32_t>(EventFlags(event)));
}

/* 0x1880586A (type 8): a release. The hover control 3 loses its mask, the focused slider (kind 7 or 8) is moved, the
 * edit control loses its mask, and the owner's kind decides one more step (0x18805A08 or 0x18805A7D). Then the tail
 * (OnMouseMove) runs. */
void GuiEventProc::OnLeftButtonUp(GuiEventStruct &event, GuiEventState &state)
{
    /* 0x1880586A: the hover control 3 is released */
    if (GuiControl *hover = CachedControl(3)) {
        state.redraw = static_cast<uint8_t>(hover->SetFlag(1, false) ? 1 : 0);
        CachedControl(3) = nullptr;
    }

    const int32_t x = static_cast<int32_t>(event.lParam & 0xFFFF);
    const int32_t y = static_cast<int32_t>(event.lParam >> 16);
    if (!GuiEventHit::OwnerMaskHit(x, y) && FocusedControl() == nullptr)
        return;

    /* 0x188058AF */
    state.handled = 1;
    LastTickCount() = GetTickCount();

    GuiControl *focused = FocusedControl();
    if (focused != nullptr && (focused->type == 7 || focused->type == kKindSlider)) {
        GuiControl *track = ControlBefore(focused);
        if (track->type != kKindSliderArea) {
            GUI_BBSupportTracePrintF(0, kIllegalSliderArea);
            return;
        }
        /* 0x18805904..0x18805997: the value of the focused slider goes to the dialog (3) with the flags */
        GuiDialogRecord *dialog = OwnerDialogOf(focused);
        const int32_t value = SliderValueOf(focused, track, dialog);
        CallDialogProc(focused, 3, static_cast<int32_t>(EventFlags(event) + static_cast<uint32_t>(value)));
    }

    /* 0x188059A0: the focused control is cleared; the edit control loses its mask unless it is the owner */
    GuiControl *editCtl = EditControl();
    GuiControl *owner = TooltipOwner();
    FocusedControl() = nullptr;
    if (editCtl != nullptr && editCtl != owner) {
        OrRedraw(state, editCtl->SetFlag(0x40, false));
        EditControl() = nullptr;
        owner = TooltipOwner();
    }

    if (owner != nullptr && owner->type <= 0x14) {
        switch (owner->type) {
        case 0:
        case 13:
        case 19:
            /* 0x18805A08: a selected owner is deselected and the dialog of the owner gets (3, key, flags) */
            if (owner->flags & 1) {
                OrRedraw(state, owner->SetFlag(1, false));
                GuiControl *now = TooltipOwner(); /* 0x18805A41 reloads the owner */
                CallDialogProc(now, 3, static_cast<int32_t>(EventFlags(event)));
            }
            break;
        case 5:
        case 20:
            /* 0x18805A7D: the owner becomes the edit control and takes the caret at x */
            EditControl() = owner;
            OrRedraw(state, owner->SetEditCaret(x));
            break;
        default:
            break;
        }
    }

    /* 0x18805A9C: the tail */
    OnMouseMove(event, state);
}

/* 0x18805A9C (type 5, and the tail of OnLeftButtonUp): the shared tail of the procedure. It starts with the mouse position, finds
 * the control under it, drags a focused slider, selects or deselects the focused and the hovered controls, releases the
 * owner's tooltip and sets the new owner, and updates the ext tooltip. */
void GuiEventProc::OnMouseMove(GuiEventStruct &event, GuiEventState &state)
{
    const uint32_t x = event.lParam & 0xFFFF;
    const uint32_t y = event.lParam >> 16;
    EventDataLow() = x;
    EventDataHigh() = y;
    LastTickCount() = GetTickCount();

    GuiControl *outCtrl = nullptr;
    int32_t outSlot = 0;
    int32_t outIndex = 0;
    const bool found = GuiEventHit::FindControlAt(static_cast<int32_t>(x), static_cast<int32_t>(y), &outCtrl, &outSlot,
                                                  &outIndex);

    GuiControl *focused = FocusedControl();
    if (focused != nullptr && (focused->type == 7 || focused->type == kKindSlider)) {
        /* 0x18805B02 */
        if (!DragFocusedSlider(event, state, focused))
            return;
    } else {
        /* 0x18805C54 and 0x18805C81: the focused control is not a slider */
        if (focused != nullptr && !(focused == outCtrl && found) && (focused->flags & 1)) {
            OrRedraw(state, focused->SetFlag(1, false));
            focused = FocusedControl(); /* 0x18805C72 reloads the focus */
        }
        if (focused != nullptr && focused == outCtrl && found && !(focused->flags & 1))
            OrRedraw(state, focused->SetFlag(1, true));
    }

    /* 0x18805CBA: the owner of the tooltip */
    GuiControl *owner = TooltipOwner();
    if (owner != nullptr) {
        if (owner == outCtrl && found)
            return; /* 0x18805D8C */

        /* 0x18805CD9..0x18805D16 */
        OrRedraw(state, owner->SetFlag(2, false));
        GuiControl *hover = CachedControl(3);
        TooltipOwner() = nullptr;
        if (hover != nullptr) {
            OrRedraw(state, hover->SetFlag(1, false));
            CachedControl(3) = nullptr;
        }

        /* 0x18805D1A: the ext tooltip (its hasSurface byte) is released */
        if (ExtTooltip().hasSurface != 0) {
            ExtTooltip().text[0] = 0;
            CallExtTooltipReset(ExtTooltip());
            ExtTooltip().dialogId = -1;
            CallExtTooltipReset(ExtTooltip());
            ExtTooltipTimer() = GetTickCount() + 0x2BC;
        }
        /* 0x18805D54: the plain tooltip */
        if (PlainTooltip().hasSurface != 0)
            PlainTooltipTimer() = GetTickCount();
        /* 0x18805D64 */
        PlainTooltip().ReleaseSurface();
        PlainTooltipReleased() = 0;
    }

    /* 0x18805D80: no owner now. Without a found control, or on the owner itself, the procedure leaves. */
    if (!found)
        return;
    if (outCtrl == TooltipOwner())
        return;

    /* 0x18805D94: the control under the point becomes the owner when nothing has the focus, or when it is the focused one */
    focused = FocusedControl();
    if (focused != nullptr && !(found && outCtrl == focused)) {
        /* 0x18805DC0: the tooltip is updated for the owner register when there is one (none in every path that gets here) */
        if (GuiControl *current = TooltipOwner())
            UpdateExtTooltip(current);
        return;
    }

    /* 0x18805DA0 */
    OrRedraw(state, outCtrl->SetFlag(2, true));
    TooltipOwner() = outCtrl;
    UpdateExtTooltip(outCtrl);
}

} /* namespace engine::guiengine */
