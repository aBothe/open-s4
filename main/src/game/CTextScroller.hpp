/* game/CTextScroller.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTEXTSCROLLER_HPP
#define S4R_CTEXTSCROLLER_HPP

#include "msvc6.h"

/* CTextScroller.cpp */

/* A text of up to 500 lines for a GUI text control with scroll buttons (briefing texts): the text is wrapped
   by the GuiEngine (a hidden measuring control), line starts are kept, the visible control gets the text
   from the current line on. */
namespace game {
struct CTextScroller {
    /* 0x00A09D30: the second scroller object (add-on picture and splash texts) */
    static CTextScroller &AddOnScroller() { return s_addOnScroller; }
    static CTextScroller s_addOnScroller; /* 0xA09D30 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    static CTextScroller &Instance() { return s_instance; }
    static CTextScroller s_instance; /* 0xA0A548 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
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
}

game::CTextScroller *CC_THISCALL S4R_CTextScroller_Init(game::CTextScroller *self, int wrapDlg, int wrapCtrl, int dlg, int ctrl, int visible);
void CC_THISCALL S4R_CTextScroller_Up(game::CTextScroller *self);
void CC_THISCALL S4R_CTextScroller_Down(game::CTextScroller *self);
const char *CC_THISCALL S4R_CTextScroller_WrapLine(game::CTextScroller *self, const char *text);
void CC_THISCALL S4R_CTextScroller_Layout(game::CTextScroller *self);
void CC_THISCALL S4R_CTextScroller_SetText(game::CTextScroller *self, const char *text);
const char *CC_STDCALL S4R_CTextScroller_SkipLineEnd(const char *from, const char *end);

#endif
