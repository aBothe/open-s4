/*
 * CLineList.cpp - CLineList, a list of 200 text lines shown by up to ten GUI controls from its top line on (class name a guess)
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CLineList.hpp"
#include "msvc6_crt.h"

using game::CLineList;

/* 0x538E00 (thiscall, no arguments; ret 0): anchor -1; count, controlCount and top 0 */
void CLineList::InitializeFields()
{
    anchor = -1;
    count = 0;
    controlCount = 0;
    top = 0;
}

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

namespace {

/* MSVCRT multibyte string functions (cdecl, through the import table; the same entries as CMenuItemList.cpp) */
unsigned char *MbsNInc(const char *s, size_t count) { return crt_mbsninc(s, count); }
int MbsNCompare(const char *a, const char *b, size_t count) { return crt_mbsncmp(a, b, count); }
char *MbsDec(const char *start, const char *current) { return crt_mbsdec(start, current); }
char *MbsInc(const char *current) { return crt_mbsinc(current); }

} /* namespace */

/* 0x539100 (thiscall, two stack arguments: the line and the control index; ret 8; returns the control index left, signed).
 * The line's text is copied to a local buffer and shown in the control ctrl (the record gets the line as its third dword), and
 * the control is made visible. When the GUI wraps the text into n lines (n > 0), the lines after the first are shown in the
 * controls above: the cut is the last blank found walking back from the byte n-1 (the walk stops at the start of the text), or the
 * byte n-1 itself when no blank is at the cut. The part before the cut goes to control ctrl - 1, the rest to ctrl. The routine returns
 * ctrl - 1 when the text does not wrap or ctrl is 0, and ctrl - 2 otherwise. The original's signed and unsigned tests are kept. */
int32_t CLineList::FillControl(int32_t line, int32_t ctrl)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    char text[kLineSize];
    const size_t length = __builtin_strlen(Line(line)) + 1;
    __builtin_memcpy(text, Line(line), length);

    Control &rec = controls[ctrl];
    gui->SetText(rec.dlg, rec.ctrl, text);
    gui->SetControlVisibility(rec.dlg, rec.ctrl, true);
    rec.extra = line;

    const int32_t wrapped = gui->GetWrapPosition(rec.dlg, rec.ctrl);
    if (wrapped <= 0)
        return ctrl - 1;

    const int32_t lastByte = wrapped - 1; /* the wrap count less one, used as the byte count of _mbsninc, as in the original */
    const char *const limit = text;       /* the walk back stops at the start of the text */
    const char blank[] = " ";             /* 0x62CC10 */
    char *cut = reinterpret_cast<char *>(MbsNInc(text, static_cast<size_t>(lastByte)));
    while (reinterpret_cast<uintptr_t>(cut) > reinterpret_cast<uintptr_t>(limit)) {
        if (MbsNCompare(cut, blank, 1) == 0)
            break;
        cut = MbsDec(text, cut);
    }
    if (MbsNCompare(cut, blank, 1) == 0)
        cut = MbsInc(cut);
    else
        cut = reinterpret_cast<char *>(MbsNInc(text, static_cast<size_t>(lastByte)));

    const char saved = *cut;
    *cut = '\0';
    if (ctrl <= 0) {
        *cut = saved;
        gui->SetText(rec.dlg, rec.ctrl, cut);
        return ctrl - 1;
    }

    /* the first part goes to the control above, with its line; the rest of the text goes to this control */
    Control &above = controls[ctrl - 1];
    gui->SetText(above.dlg, above.ctrl, text);
    gui->SetControlVisibility(above.dlg, above.ctrl, true);
    above.extra = line;
    *cut = saved;
    gui->SetText(rec.dlg, rec.ctrl, cut);
    return ctrl - 2;
}

/* hook entry points: the object is in ECX, the arguments are on the stack (see CStateMD2Briefing.cpp) */
int32_t CC_THISCALL S4R_CLineList_FillControl(CLineList *self, int32_t line, int32_t ctrl)
{
    const int32_t result = self->FillControl(line, ctrl);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x538E00 (thiscall, ret 0): the static initializer's call; nothing reads eax after it */
void CC_THISCALL S4R_CLineList_InitializeFields(CLineList *self) { self->InitializeFields(); }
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
