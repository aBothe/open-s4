/* game/CScreenManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSCREENMANAGER_HPP
#define S4R_CSCREENMANAGER_HPP

#include "msvc6.h"
#include "engine/IGuiEngine.hpp"

/* guiscreens.cpp */

/* The screen manager (a singleton behind 0xA30E54; the class names here are guesses, none has RTTI):
   it knows which GUI graphics file (screen) is loaded for the current GuiEngine and swaps it. */
struct CScreenManager {
    int current; /* the screen's graphics file, -1: none */

    static CScreenManager *Get();     /* 0x572480: created on first use */
    static void            Reset();   /* 0x5724f0: forget the screen */
    static void            Destroy(); /* 0x572500 */
    CScreenManager        *Construct(); /* 0x572530 */
    /* 0x572550: replace the GuiEngine by a new one that shows graphics file `screen` with the given GUI
       set and dialog; false when it could not be created or initialised */
    bool Show(int screen, void *guiSet, int dialog, GuiDialogProc proc);
    int  Current();                   /* 0x5726b0 */
};

/* A text of up to 500 lines for a GUI text control with scroll buttons (briefing texts): the text is wrapped
   by the GuiEngine (a hidden measuring control), line starts are kept, the visible control gets the text
   from the current line on. */
struct CTextScroller {
    const char *lines[500]; /* +0x000: start of each line */
    int         count;      /* +0x7D0 */
    int         current;    /* +0x7D4: first visible line */
    int         wrapDlg;    /* +0x7D8: the measuring control (hidden, as wide as the shown one) */
    int         wrapCtrl;   /* +0x7DC */
    int         dlg;        /* +0x7E0: the shown control */
    int         ctrl;       /* +0x7E4 */
    int         visible;    /* +0x7E8: lines that fit in it */
    const char *text;       /* +0x7EC */

    CTextScroller *Init(int wrapDlg, int wrapCtrl, int dlg, int ctrl, int visible); /* 0x572750 */
    void           Up();                         /* 0x5727a0 */
    void           Down();                       /* 0x5727e0 */
    const char    *WrapLine(const char *text);   /* 0x572830: the start of the next line, NULL at the end */
    void           Layout();                     /* 0x572ae0 */
    void           SetText(const char *text);    /* 0x572b30 */
    static const char *SkipLineEnd(const char *from, const char *end); /* 0x572a70 */
};

CScreenManager *CC_CDECL S4R_CScreenManager_Get();
void CC_CDECL S4R_CScreenManager_Reset();
void CC_CDECL S4R_CScreenManager_Destroy();
CScreenManager *CC_THISCALL S4R_CScreenManager_Construct(CScreenManager *self);
bool CC_THISCALL S4R_CScreenManager_Show(CScreenManager *self, int screen, void *guiSet, int dialog, GuiDialogProc proc);
int CC_THISCALL S4R_CScreenManager_Current(CScreenManager *self);
CTextScroller *CC_THISCALL S4R_CTextScroller_Init(CTextScroller *self, int wrapDlg, int wrapCtrl, int dlg, int ctrl, int visible);
void CC_THISCALL S4R_CTextScroller_Up(CTextScroller *self);
void CC_THISCALL S4R_CTextScroller_Down(CTextScroller *self);
const char *CC_THISCALL S4R_CTextScroller_WrapLine(CTextScroller *self, const char *text);
void CC_THISCALL S4R_CTextScroller_Layout(CTextScroller *self);
void CC_THISCALL S4R_CTextScroller_SetText(CTextScroller *self, const char *text);
const char *CC_STDCALL S4R_CTextScroller_SkipLineEnd(const char *from, const char *end);

#endif
