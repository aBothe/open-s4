/**
 * @file CTextScroller.cpp
 * @brief CTextScroller
 * @details
 *   CTextScroller (CTextScroller.hpp): the text scroller of the briefing and other dialogs
 */

/* CTextScroller.cpp - CTextScroller (CTextScroller.hpp): the text scroller of the briefing and other dialogs */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "game/CTextScroller.hpp"
#include "config/CConfigManager.hpp"
using game::CTextScroller;

#define mbs_ninc ((char *(CC_CDECL *)(const char *, size_t))IAT_PTR(0x005C16FC))
#define mbs_ncmp ((int (CC_CDECL *)(const char *, const char *, size_t))IAT_PTR(0x005C1700))
#define mbs_dec  ((char *(CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C1704))
#define mbs_inc  ((char *(CC_CDECL *)(const char *))IAT_PTR(0x005C1708))
#define STR_LF   ((const char *)0x0064EC4C) /* "\n" */
#define STR_SP   ((const char *)0x0062CC10) /* " " */
#define STR_CR   ((const char *)0x00661998) /* "\r" */

static_assert(sizeof(CTextScroller) == 0x7F0, "CTextScroller layout");
static_assert(offsetof(CTextScroller, count) == 0x7D0, "CTextScroller layout");
static_assert(offsetof(CTextScroller, text) == 0x7EC, "CTextScroller layout");

/* 0x572750 (ret 0x14): clears the lines only, not the count and position */
CTextScroller *CTextScroller::Init(int wrapDlg_, int wrapCtrl_, int dlg_, int ctrl_, int visible_)
{
    __builtin_memset(lines, 0, sizeof lines);
    wrapDlg  = wrapDlg_;
    dlg      = dlg_;
    wrapCtrl = wrapCtrl_;
    visible  = visible_;
    ctrl     = ctrl_;
    return this;
}

/* 0x5727A0 */
void CTextScroller::Up()
{
    if (current > 0) {
        current--;
        engine::IGuiEngine::Current()->SetText(dlg, ctrl, lines[current]);
    }
}

/* 0x5727E0 */
void CTextScroller::Down()
{
    if (current <= count - visible) {
        current++;
        engine::IGuiEngine::Current()->SetText(dlg, ctrl, lines[current]);
    }
}

/* 0x572A70 (ret 8): from the start of a line to the end of its paragraph: the position after the next
   CR LF before `end`, or where the search stopped */
const char *CTextScroller::SkipLineEnd(const char *from, const char *end)
{
    const char *p = from;
    while (p < end && mbs_ncmp(p, STR_CR, 1) != 0)
        p = mbs_inc(p);
    if (mbs_ncmp(p, STR_CR, 1) == 0)
        return mbs_inc(mbs_inc(p));
    return p;
}

/* 0x572830 (ret 4): lets the GuiEngine measure the text in the hidden control (GetWrapPosition: how many
   characters fit, 0 when all do) and breaks the line at a line feed or space near that position, else at it */
const char *CTextScroller::WrapLine(const char *text_)
{
    engine::IGuiEngine::Current()->SetText(wrapDlg, wrapCtrl, text_);
    int n = engine::IGuiEngine::Current()->GetWrapPosition(wrapDlg, wrapCtrl);

    if (::config::CConfigManager::Language() == 6 || ::config::CConfigManager::Language() == 7) {
        if (n == 0)
            return NULL;
        const char *end = text_ + strlen(text_);
        const char *p   = mbs_ninc(text_, (size_t)n);
        if (mbs_ncmp(p, STR_LF, 1) == 0)
            return SkipLineEnd(text_, mbs_inc(p));
        if (mbs_ncmp(p, STR_SP, 1) == 0)
            return SkipLineEnd(text_, mbs_inc(p));
        if (p + 1 < end && mbs_ncmp(p, STR_LF, 1) == 0) /* dead code of the original */
            p = mbs_inc(p);
        return SkipLineEnd(text_, p);
    }

    if (n <= 0)
        return NULL;
    const char *end = text_ + strlen(text_);
    const char *p   = mbs_ninc(text_, (size_t)(n - 1));
    if (mbs_ncmp(p, STR_LF, 1) == 0 || mbs_ncmp(p, STR_SP, 1) == 0)
        return SkipLineEnd(text_, mbs_inc(p));
    if (p + 1 < end) {
        const char *q = mbs_inc(p);
        if (mbs_ncmp(q, STR_SP, 1) == 0) /* the character after the position is a space: break there */
            return SkipLineEnd(text_, mbs_inc(q));
        /* (the original tests for a line feed at p once more here: it is not one, as checked above) */
    }
    /* search a space backwards */
    if (p > text_) {
        for (;;) {
            if (mbs_ncmp(p, STR_SP, 1) == 0)
                break;
            p = mbs_dec(text_, p);
            if (!(p > text_))
                break;
        }
    }
    if (mbs_ncmp(p, STR_SP, 1) == 0)
        return SkipLineEnd(text_, mbs_inc(p));
    return SkipLineEnd(text_, mbs_ninc(text_, (size_t)(n - 1))); /* none: break at the position */
}

/* 0x572AE0 */
void CTextScroller::Layout()
{
    const char *p = text;
    count         = 0;
    for (int i = 0; i < 500; i++) {
        count++;
        lines[i] = p;
        p        = WrapLine(p);
        if (!p)
            break;
    }
}

/* 0x572B30 (ret 4) */
void CTextScroller::SetText(const char *text_)
{
    text = text_;
    Layout();
    current = 0;
    engine::IGuiEngine::Current()->SetText(dlg, ctrl, lines[0]);
}

CTextScroller *CC_THISCALL S4R_CTextScroller_Init(CTextScroller *self, int wrapDlg, int wrapCtrl, int dlg, int ctrl, int visible)
{
    return self->Init(wrapDlg, wrapCtrl, dlg, ctrl, visible);
}
void CC_THISCALL S4R_CTextScroller_Up(CTextScroller *self) { self->Up(); }
void CC_THISCALL S4R_CTextScroller_Down(CTextScroller *self) { self->Down(); }
const char *CC_THISCALL S4R_CTextScroller_WrapLine(CTextScroller *self, const char *text) { return self->WrapLine(text); }
void CC_THISCALL S4R_CTextScroller_Layout(CTextScroller *self) { self->Layout(); }
void CC_THISCALL S4R_CTextScroller_SetText(CTextScroller *self, const char *text) { self->SetText(text); }
const char *CC_STDCALL S4R_CTextScroller_SkipLineEnd(const char *from, const char *end)
{
    return CTextScroller::SkipLineEnd(from, end);
}
