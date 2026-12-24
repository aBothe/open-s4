/*
 * CLineList.cpp - CLineList, a list of 200 text lines shown by up to ten GUI controls from its top line on (class name a guess)
 */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "game/CLineList.hpp"

using game::CLineList;

/* 0x539010 (thiscall, no arguments; ret 0): every line becomes the empty text engine::IGuiEngine::EmptyText() (copied with its NUL), the
   count becomes 0 and the anchor -1. Returns true. */
bool CLineList::Reset()
{
    const size_t emptyBytes = __builtin_strlen(engine::IGuiEngine::EmptyText()) + 1;
    for (int32_t i = 0; i < kMaxLines; ++i)
        __builtin_memcpy(Line(i), engine::IGuiEngine::EmptyText(), emptyBytes);
    count  = 0;
    anchor = -1;
    return true;
}

/* 0x539070 (thiscall; ret 8; the arguments are the count n (first) and the records): every control in use is hidden
   (SetControlVisibility with false), then n records (dlg, ctrl, extra; 12 bytes each) are copied to the start of the
   object (the original has no bounds check; n is at most ten) and the count becomes n. Returns true. */
bool CLineList::SetControls(int32_t n, const Control *records)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    for (int32_t i = 0; i < controlCount; ++i)
        gui->SetControlVisibility(controls[i].dlg, controls[i].ctrl, false);
    for (int32_t i = 0; i < n; ++i)
        controls[i] = records[i];
    controlCount = n;
    return true;
}

/* 0x538E30 (thiscall, one argument, the text; ret 4). A full list (200 lines) first drops its first line (RemoveLine(0)).
   A text longer than 200 bytes is refused (false). Otherwise the text is copied with its NUL (len + 1 bytes) to the line
   at count and the count grows by one (true). Faithful to the original: a 200-byte text writes its NUL into the next
   line's first byte, or into the anchor for the last line. */
bool CLineList::AddLine(const char *text)
{
    if (count >= kMaxLines)
        RemoveLine(0);
    const size_t len = __builtin_strlen(text);
    if (len > (size_t)kLineSize)
        return false;
    __builtin_memcpy(Line(count), text, len + 1);
    ++count;
    return true;
}

/* 0x538F70 (thiscall, one argument, the index; ret 4). An index at or past the count is refused (false). Otherwise the lines
   after it move up one (each with its NUL), the count drops by one and the top is set again (SetTop) with the top moved
   up by one when the removed line was above it. Returns true. */
bool CLineList::RemoveLine(int32_t index)
{
    if (index >= count)
        return false;
    const int32_t last = count - 1;
    if (index < last) {
        for (int32_t i = index; i < last; ++i)
            __builtin_memcpy(Line(i), Line(i + 1), __builtin_strlen(Line(i + 1)) + 1);
    }
    count = last;
    int32_t newTop = top;
    if (index < newTop)
        --newTop;
    SetTop(newTop);
    return true;
}

/* 0x538EE0 (thiscall, one argument, the new top; ret 4). Every control in use is hidden first. The top is clamped: below
   the count it is kept (0 when negative), otherwise it becomes count - 1. Then, from the top line down, FillControl (the
   original 0x539100) fills the controls from the last one up, while it returns a control index that is not negative.
   Returns true. */
bool CLineList::SetTop(int32_t newTop)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    for (int32_t i = 0; i < controlCount; ++i)
        gui->SetControlVisibility(controls[i].dlg, controls[i].ctrl, false);

    if (newTop < count) {
        if (newTop < 0)
            newTop = 0;
    } else {
        newTop = count - 1;
    }
    top = newTop;

    int32_t ctrl = controlCount - 1;
    if (ctrl >= 0 && top >= 0) {
        int32_t line = top;
        do {
            ctrl = FillControl(line--, ctrl); /* the original does not test the line inside the loop */
        } while (ctrl >= 0);
    }
    return true;
}

/* 0x539100 (thiscall, two arguments: the line and the control index; ret 8). Not ported: called through its address. */
int32_t CLineList::FillControl(int32_t line, int32_t ctrl)
{
    return ((int32_t(CC_THISCALL *)(CLineList *, int32_t, int32_t))0x00539100)(this, line, ctrl);
}

/* hook entry points: the object is in ECX, the arguments are on the stack (see CStateMD2Briefing.cpp) */
bool CC_THISCALL S4R_CLineList_Reset(CLineList *self) { return self->Reset(); }
bool CC_THISCALL S4R_CLineList_SetControls(CLineList *self, int32_t n, const CLineList::Control *records) { return self->SetControls(n, records); }
bool CC_THISCALL S4R_CLineList_AddLine(CLineList *self, const char *text) { return self->AddLine(text); }
bool CC_THISCALL S4R_CLineList_RemoveLine(CLineList *self, int32_t index) { return self->RemoveLine(index); }
bool CC_THISCALL S4R_CLineList_SetTop(CLineList *self, int32_t newTop) { return self->SetTop(newTop); }

/* 0x5392F0 (cdecl, one argument: the text; plain ret): the count is read from the shared list before SetTop, so the
   top becomes the last line. The original leaves GuiSound's result in eax; a void return is kept (no caller reads it). */
void CLineList::AddLineShowLast(const char *text)
{
    CLineList &list = Shared();
    list.AddLine(text);
    list.SetTop(list.count - 1);
    S4R_GuiSound(1);
}

void CC_CDECL S4R_CLineList_AddLineShowLast(const char *text) { CLineList::AddLineShowLast(text); }
