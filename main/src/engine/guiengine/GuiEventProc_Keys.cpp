/* GuiEventProc_Keys.cpp - the keyboard and edit cases of the GuiEngine2 event procedure 0x18804B60:
 *   GuiEventProc::OnChar at 0x18804BE9 (event type 13: typed characters, backspace, enter, escape),
 *   GuiEventProc::OnMouseWheel at 0x18804E3C (event type 14: owner mask hit, dialog procedure 10),
 *   GuiEventProc::OnKeyDown at 0x18804EB1 (event type 11: END, HOME, LEFT, RIGHT, DELETE of the edit field).
 * Written from the listing of GuiEngine2.dll (image base 0x18800000). The shared start (0x18804B60..0x18804BE8) and end
 * (0x18805EF8..0x18805F11, redraw test 0x18805EDF, render 0x18805EE7) belong to the procedure itself.
 *
 * The end of the original is modelled through GuiEventState:
 *   jump to 0x18805EF8 (return now, no redraw test)  -> return, with state.redraw left 0 (or as set, see below)
 *   jump to 0x18805EDF (redraw test)                 -> return, state.redraw as set; the procedure renders when it is set
 *   jump to 0x18805EE7 (render at once)              -> state.redraw = 1
 * state.handled is the [esp+0x12] byte of the original. Only OnMouseWheel (type 14) returns handled directly, without the end.
 *
 * Stack arguments are cdecl (the caller pops). Helper calls are the rebuilt members (GuiControl, GuiEditKeys, GuiEventHit);
 * the dialog procedures are called through DialogProcTable() like the original's call [id * 4 + 0x18811588].
 * The original's character string buffers are the text pool slot of the control (TextPool, 300 bytes per slot). */
#include <stddef.h>
#include <stdint.h>
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEditKeys.hpp"
#include "engine/guiengine/GuiEventHit.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

namespace {

/* the largest text length an edit field takes from the character insert (OnChar 0x18804C31: the length byte is clamped) */
const uint32_t kMaxEditText = 0x7D;

/* the bytes of one text slot (0x18804C67: textSlot * 75 * 4) */
const int32_t kTextSlotBytes = 300;

/* the edit caret state (EditCaretState) that every change of the edit field sets to 3 */
const int32_t kCaretStateChanged = 3;

/* the flag bits that the edit cases use: 0x80 (no notification) and 0x40 (pending) */
const uint8_t kFlagNoNotify = 0x80;
const uint8_t kFlagPending = 0x40;

/* the dialog procedure events of the edit field (the event numbers of the original's pushes) */
const int32_t kEventTextChanged = 2;   /* 0x18804DFD and 0x18804FA0: after a change of the text */
const int32_t kEventEnter = 3;         /* 0x18804D10: Enter (key 0x0D) */
const int32_t kEventEscape = 4;        /* 0x18804CCC: Escape (key 0x1B) */
const int32_t kEventOwnerMask = 10;    /* 0x18804E3C: the dialog procedure of an owner mask hit */

/* the text slot of the control: TextPool() + textSlot * 300 (the slot index is a signed byte) */
char *TextSlotOf(const GuiControl *ctrl)
{
    return TextPool() + int32_t(int8_t(ctrl->textSlot)) * kTextSlotBytes;
}

/* the dialog procedure of a control (the original's inline sequence): the dialog of ctrl is found through the set base
 * (GuiSetBase() + the dword at +0x10 + dialogIndex * 4), its id is the word at its record, and the procedure gets
 * (event, packed, param) with packed = (flags << 16) + id of the control. */
void CallControlDialog(const GuiControl *ctrl, int32_t event, int32_t param)
{
    uint8_t *base = GuiSetBase();
    uint32_t recordOffset = *reinterpret_cast<uint32_t *>(base + 0x10 + uint32_t(ctrl->dialogIndex) * 4);
    const GuiDialogRecord *record = reinterpret_cast<const GuiDialogRecord *>(base + recordOffset);
    int32_t packed = int32_t((uint32_t(ctrl->flags) << 16) + uint32_t(ctrl->id));
    DialogProcTable()[record->id](event, packed, param);
}

/* the start of every change of the text (0x1880B0D4 = 3, then SetFlag(ctrl, 0x80, true)): the caret state and the no
 * notification flag. The original sets the caret before the flag call. */
void MarkEditChanged(GuiControl *ctrl)
{
    EditCaretState() = kCaretStateChanged;
    ctrl->SetFlag(kFlagNoNotify, true);
}

/* the characters of the field are counted in the text slot (_mbstrlen of the slot) */
size_t TextLength(const GuiControl *ctrl)
{
    return GUI_mbstrlen(TextSlotOf(ctrl));
}

/* key 0x08 (backspace), original 0x18804D76: removes the character before the caret. Redraws unless nothing is removed. */
void EditBackspace(GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    if (ctrl->charCount == 0) {
        return;
    }
    if (!GuiEventHit::RemoveCharAt(TextSlotOf(ctrl), int32_t(ctrl->charCount) - 1)) {
        return;
    }
    MarkEditChanged(EditControl());
    ctrl = EditControl();
    ctrl->charCount = uint8_t(ctrl->charCount - 1);
    EditControl()->MeasureCharWidths();
    ctrl = EditControl();
    ctrl->dirty = 1;
    ctrl->WrapText(0);
    CallControlDialog(EditControl(), kEventTextChanged, 0);
    state.redraw = 1;
}

/* keys 0x0D (Enter, event 3) and 0x1B (Escape, event 4), original 0x18804D10 and 0x18804CCC: the dialog gets the event, and
 * the edit field is left when the control has no pending flag. The redraw result is the SetFlag(0x40, false) result. */
void EditLeave(GuiEventState &state, int32_t event)
{
    GuiControl *ctrl = EditControl();
    state.redraw = ctrl->SetFlag(kFlagPending, false) ? 1 : 0;
    CallControlDialog(EditControl(), event, 0);
    if ((EditControl()->flags & kFlagPending) == 0) {
        EditControl() = nullptr;
    }
    /* the original jumps to 0x18805EDF: the procedure renders when state.redraw is set */
}

/* any other key of OnChar (original 0x18804C1A): inserts the character at the caret. Accepted by the edit field's filter. */
void EditTypeCharacter(GuiEventStruct &event, GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    if (!GuiEditKeys::IsAcceptedEditChar(int32_t(event.wParam), uint8_t(ctrl->editFlags))) {
        return;
    }
    ctrl = EditControl();
    uint32_t maxLen = ctrl->editMaxLen < kMaxEditText ? ctrl->editMaxLen : kMaxEditText;
    if (!GuiEventHit::InsertCharAt(TextSlotOf(ctrl), int32_t(maxLen), int32_t(ctrl->charCount), int32_t(event.wParam))) {
        return;
    }
    MarkEditChanged(EditControl());
    ctrl = EditControl();
    ctrl->charCount = uint8_t(ctrl->charCount + 1);
    EditControl()->MeasureCharWidths();
    ctrl = EditControl();
    ctrl->dirty = 1;
    ctrl->WrapText(1);
    CallControlDialog(EditControl(), kEventTextChanged, 0);
    state.redraw = 1;
}

/* key 0x23 (END), original 0x18804FFD: the caret goes to the end of the text, the text is counted again and wrapped (mode 2) */
void EditEnd(GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    if (static_cast<int8_t>(ctrl->textSlot) < 0) {
        return;
    }
    size_t length = TextLength(ctrl);
    if (ctrl->charCount >= length) {
        return;
    }
    MarkEditChanged(EditControl());
    ctrl = EditControl();
    ctrl->charCount = uint8_t(TextLength(ctrl));
    ctrl->dirty = 1;
    ctrl->WrapText(2);
    state.redraw = 1;
}

/* key 0x24 (HOME), original 0x18804FB1: the caret goes to the start, the skip of the wrapped text is cleared */
void EditHome(GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    if (ctrl->charCount == 0) {
        return;
    }
    MarkEditChanged(ctrl);
    ctrl = EditControl();
    ctrl->wrapSkip = 0;
    ctrl->charCount = 0;
    ctrl->dirty = 1;
    state.redraw = 1;
}

/* key 0x25 (LEFT), original 0x1880509A: the caret moves one character back, the text is wrapped from the start (mode 0) */
void EditLeft(GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    if (ctrl->charCount == 0) {
        return;
    }
    MarkEditChanged(ctrl);
    ctrl = EditControl();
    ctrl->charCount = uint8_t(ctrl->charCount - 1);
    ctrl->dirty = 1;
    ctrl->WrapText(0);
    state.redraw = 1;
}

/* key 0x27 (RIGHT), original 0x188050ED: the caret moves one character forward when the text has more characters */
void EditRight(GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    if (static_cast<int8_t>(ctrl->textSlot) < 0) {
        return;
    }
    size_t length = TextLength(ctrl);
    if (ctrl->charCount >= length) {
        return;
    }
    MarkEditChanged(EditControl());
    ctrl = EditControl();
    ctrl->charCount = uint8_t(ctrl->charCount + 1);
    ctrl->dirty = 1;
    ctrl->WrapText(1);
    state.redraw = 1;
}

/* key 0x2E (DELETE), original 0x18804EE1: removes the character after the caret; the caret stays. The text is not wrapped
 * again, the dialog gets the text event and the field is redrawn. */
void EditDelete(GuiEventState &state)
{
    GuiControl *ctrl = EditControl();
    uint32_t caret = ctrl->charCount;
    size_t length = TextLength(ctrl);
    if (caret >= length) {
        return;
    }
    ctrl = EditControl();
    if (!GuiEventHit::RemoveCharAt(TextSlotOf(ctrl), int32_t(caret))) {
        return;
    }
    MarkEditChanged(EditControl());
    EditControl()->MeasureCharWidths();
    ctrl = EditControl();
    ctrl->dirty = 1;
    CallControlDialog(ctrl, kEventTextChanged, 0);
    state.redraw = 1;
}

} /* namespace */

/* 0x18804BE9 (event type 13; a case of the procedure, no own convention): the key of the edit field, wParam of the event.
 * Returns with handled 0 when EditControl() is null. Keys 8, 0x0D and 0x1B have their own cases, every other key goes to
 * the character insert. */
void GuiEventProc::OnChar(GuiEventStruct &event, GuiEventState &state)
{
    if (EditControl() == nullptr) {
        return;
    }
    state.handled = 1;
    switch (event.wParam) {
    case 0x08:
        EditBackspace(state);
        break;
    case 0x0D:
        EditLeave(state, kEventEnter);
        break;
    case 0x1B:
        EditLeave(state, kEventEscape);
        break;
    default:
        EditTypeCharacter(event, state);
        break;
    }
}

/* 0x18804E3C (event type 14; the original returns al = handled at once, so it skips the end): the owner mask hit of the
 * point in lParam (x = low word, y = high word). A hit on an open dialog calls its procedure with (10, wParam, lParam). */
void GuiEventProc::OnMouseWheel(GuiEventStruct &event, GuiEventState &state)
{
    int32_t x = int32_t(event.lParam & 0xFFFF);
    int32_t y = int32_t(event.lParam >> 16);
    if (!GuiEventHit::OwnerMaskHit(x, y)) {
        return;
    }
    GuiDialogRecord *record = nullptr;
    GuiEventHit::FindOpenedDialogAt(x, y, &record);
    if (record == nullptr) {
        return;
    }
    state.handled = 1;
    DialogProcTable()[record->id](kEventOwnerMask, int32_t(event.wParam), int32_t(event.lParam));
    /* the original returns here (ret 4 with al = handled), so the redraw test of the end does not run */
    state.redraw = 0;
}

/* 0x18804EB1 (event type 11): the key of the edit field's cursor. Keys 0x23, 0x24, 0x25, 0x27 and 0x2E have their own
 * case; every other key returns handled (set above) with nothing done. */
void GuiEventProc::OnKeyDown(GuiEventStruct &event, GuiEventState &state)
{
    if (EditControl() == nullptr) {
        return;
    }
    state.handled = 1;
    switch (event.wParam) {
    case 0x23:
        EditEnd(state);
        break;
    case 0x24:
        EditHome(state);
        break;
    case 0x25:
        EditLeft(state);
        break;
    case 0x27:
        EditRight(state);
        break;
    case 0x2E:
        EditDelete(state);
        break;
    default:
        break;
    }
}

} /* namespace engine::guiengine */
