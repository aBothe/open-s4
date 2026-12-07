/*
 * guiscreens.cpp - CScreenManager (0xA30E54) and CTextScroller (the briefing text scroller at 0xA0A548 and the
 * scrollers of other dialogs)
 */
#include "s4.h"

#define g_pScreenManager GAME_VAR(CScreenManager *, 0x00A30E54)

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

/* ------------------------------------------------------------------------ */
/* CScreenManager                                                            */
/* ------------------------------------------------------------------------ */

/* 0x572530 */
CScreenManager *CScreenManager::Construct()
{
    current = -1;
    return this;
}

/* 0x572480. bug of the original kept: when the allocation fails the null pointer is written through */
CScreenManager *CScreenManager::Get()
{
    if (!g_pScreenManager) {
        CScreenManager *m = (CScreenManager *)operator new(sizeof(CScreenManager));
        g_pScreenManager  = m ? m->Construct() : NULL;
        g_pScreenManager->current = -1;
    }
    return g_pScreenManager;
}

/* 0x5724F0 */
void CScreenManager::Reset()
{
    if (g_pScreenManager)
        g_pScreenManager->current = -1;
}

/* 0x572500 */
void CScreenManager::Destroy()
{
    if (g_pScreenManager) {
        operator delete(g_pScreenManager);
        g_pScreenManager = NULL;
    }
}

/* 0x572550 (ret 0x10) */
bool CScreenManager::Show(int screen, void *guiSet, int dialog, GuiDialogProc proc)
{
    if (!g_pGfxManager)
        return false;
    if (!g_pGfxEngine)
        return false;
    if (IGuiEngine *old = g_pGuiEngine) {
        IGuiEngine_dtor(old);
        operator delete(old);
        /* the old screen's graphics file is released if it is loaded; bug of the original kept: at -1 (no
           screen) the slot before the first one is read */
        if (*(void **)((char *)g_pGfxManager + 0x88C + current * 16))
            g_pGfxManager->DisableGfxFile(current);
    }
    g_pGfxManager->EnableGfxFile(screen, 9, true, -1);
    IGuiEngine *gui = (IGuiEngine *)operator new(1);
    if (gui)
        IGuiEngine_ctor(gui);
    g_pGuiEngine = gui;
    if (!gui)
        return false;
    if (!gui->Init(g_pGfxEngine, g_pGfxManager, guiSet, dialog, proc, g_cfgLanguage))
        return false;
    g_pGuiEngine->CloseDialog(dialog);
    current = screen;
    return true;
}

/* 0x5726B0 */
int CScreenManager::Current()
{
    if (!g_pGfxManager) {
        current = -1;
        return -1;
    }
    return current;
}

CScreenManager *CC_CDECL S4R_CScreenManager_Get() { return CScreenManager::Get(); }
void CC_CDECL S4R_CScreenManager_Reset() { CScreenManager::Reset(); }
void CC_CDECL S4R_CScreenManager_Destroy() { CScreenManager::Destroy(); }
CScreenManager *CC_THISCALL S4R_CScreenManager_Construct(CScreenManager *self) { return self->Construct(); }
bool CC_THISCALL S4R_CScreenManager_Show(CScreenManager *self, int screen, void *guiSet, int dialog, GuiDialogProc proc)
{
    return self->Show(screen, guiSet, dialog, proc);
}
int CC_THISCALL S4R_CScreenManager_Current(CScreenManager *self) { return self->Current(); }

/* ------------------------------------------------------------------------ */
/* CTextScroller                                                             */
/* ------------------------------------------------------------------------ */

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
        g_pGuiEngine->SetText(dlg, ctrl, lines[current]);
    }
}

/* 0x5727E0 */
void CTextScroller::Down()
{
    if (current <= count - visible) {
        current++;
        g_pGuiEngine->SetText(dlg, ctrl, lines[current]);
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
    g_pGuiEngine->SetText(wrapDlg, wrapCtrl, text_);
    int n = g_pGuiEngine->GetWrapPosition(wrapDlg, wrapCtrl);

    if (g_cfgLanguage == 6 || g_cfgLanguage == 7) {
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
    g_pGuiEngine->SetText(dlg, ctrl, lines[0]);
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
