/* game/CLineList.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CLINELIST_HPP
#define S4R_CLINELIST_HPP

#include <stddef.h>
#include "msvc6.h"

/* CLineList.cpp */

/* A list of up to 200 text lines of 200 bytes each (the lines are NUL-terminated C strings), shown by up to ten GUI
   controls from the line at `top` on. The class has no name in the original; the name is a guess from its job.
   Layout (the object, 0x9CC8 bytes): the controls at +0 (ten 12-byte records; 0x78 bytes), the lines at +0x78,
   the anchor at +0x9CB8 (set to -1 by Reset; its reader is not in this class), the line count at +0x9CBC, the
   control count at +0x9CC0 and the top line at +0x9CC4. */
namespace game {
class CLineList {
public:
    /* one control of the list: the dialog, the control and a third dword that this class does not read (its use is
       in the helper FillControl, the original 0x539100, not here) */
    struct Control {
        int32_t dlg;
        int32_t ctrl;
        int32_t extra;
    };

    static constexpr int32_t kMaxLines    = 200;
    static constexpr int32_t kLineSize    = 200;
    static constexpr int32_t kMaxControls = 10;

    Control controls[kMaxControls]; /* +0x000 */
    char    lines[kMaxLines * kLineSize]; /* +0x078 */
    int32_t anchor;                 /* +0x9CB8: -1 after Reset (guess: a saved line) */
    int32_t count;                  /* +0x9CBC: lines in use */
    int32_t controlCount;           /* +0x9CC0: controls in use */
    int32_t top;                    /* +0x9CC4: the first line shown */

    char *Line(int32_t index) { return lines + index * kLineSize; }

    /* 0x538E00 (thiscall, no arguments; ret 0): the constructor part of the static initializer 0x5392C0: anchor is -1, count,
       controlCount and top are 0. The lines are not touched. */
    void InitializeFields();
    bool Reset();                                         /* 0x539010 (thiscall, no arguments; ret 0): empties the lines */
    bool SetControls(int32_t n, const Control *records);  /* 0x539070 (thiscall; ret 8): hides the controls, then takes n records */
    bool AddLine(const char *text);                       /* 0x538E30 (thiscall; ret 4): appends a line (drops the first when full) */
    bool RemoveLine(int32_t index);                       /* 0x538F70 (thiscall; ret 4): removes a line, the top is kept on it */
    bool SetTop(int32_t newTop);                          /* 0x538EE0 (thiscall; ret 4): hides the controls, sets the top, fills them */
    /* 0x538EB0 (thiscall, one stack argument: the line; ret 4; returns true in al): the anchor is the line when it is below count
       (signed), else count - 1 */
    bool SetAnchor(int32_t line);
    /* 0x539100 (thiscall, two stack arguments: the line and the control index; ret 8): shows the line's text in control ctrl, and
       the wrapped rest in the controls above it. Returns the control index left (see CLineList.cpp). */
    int32_t FillControl(int32_t line, int32_t ctrl);

    /* the global list the next function uses (the object at 0xA0BB90; the name is a guess) */
    static CLineList &Shared() { alignas(4) static uint8_t storage[0x9CC8]; return *reinterpret_cast<CLineList *>(storage); }
    /* 0x5392F0 (cdecl, one argument: the text; ret): AddLine on Shared(), then SetTop(count - 1) so the new last line
       is shown, then GUI sound 1 (pointer enters a control) */
    static void AddLineShowLast(const char *text);
};
static_assert(offsetof(CLineList, controls) == 0x000, "CLineList::controls at +0");
static_assert(offsetof(CLineList, lines) == 0x078, "CLineList::lines at +0x78");
static_assert(offsetof(CLineList, anchor) == 0x9CB8, "CLineList::anchor at +0x9CB8");
static_assert(offsetof(CLineList, count) == 0x9CBC, "CLineList::count at +0x9CBC");
static_assert(offsetof(CLineList, controlCount) == 0x9CC0, "CLineList::controlCount at +0x9CC0");
static_assert(offsetof(CLineList, top) == 0x9CC4, "CLineList::top at +0x9CC4");
static_assert(sizeof(CLineList) == 0x9CC8, "CLineList size");
static_assert(sizeof(CLineList::Control) == 0xC, "CLineList::Control is 12 bytes");
}

void CC_THISCALL S4R_CLineList_InitializeFields(game::CLineList *self); /* 0x538E00 (ret 0) */
bool CC_THISCALL S4R_CLineList_Reset(game::CLineList *self);
bool CC_THISCALL S4R_CLineList_SetControls(game::CLineList *self, int32_t n, const game::CLineList::Control *records);
bool CC_THISCALL S4R_CLineList_AddLine(game::CLineList *self, const char *text);
bool CC_THISCALL S4R_CLineList_RemoveLine(game::CLineList *self, int32_t index);
bool CC_THISCALL S4R_CLineList_SetTop(game::CLineList *self, int32_t newTop);
void CC_CDECL S4R_CLineList_AddLineShowLast(const char *text);
int32_t CC_THISCALL S4R_CLineList_FillControl(game::CLineList *self, int32_t line, int32_t ctrl); /* 0x539100 (thiscall, ret 8) */
bool CC_THISCALL S4R_CLineList_SetAnchor(game::CLineList *self, int32_t line); /* 0x538EB0 (ret 4) */

#endif
