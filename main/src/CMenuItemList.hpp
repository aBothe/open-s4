/* CMenuItemList.hpp - the menu item list of S4_Main.exe: a global object at 0xA18278 (no vtable). It holds up to 200 items, each an
 * id (+0x186E0) and a text of at most 500 bytes (+0x40, the text is kept with its NUL). The rows at +0 are the dialog controls that
 * show the items (GuiEngine2 SetControlVisibility). Field names are guesses from the menu messages 0x264..0x27A that use it.
 * Rebuilt here: 0x562540 (Reset), 0x5624C0 (RemoveAt), 0x562360 (Add), 0x562420 (Refresh) and 0x562600 (WrapItem). */
#ifndef S4R_CMENUITEMLIST_HPP
#define S4R_CMENUITEMLIST_HPP

#include "msvc6.h"

class CMenuItemList {
public:
    static constexpr int32_t kMaxItems = 200;
    static constexpr uint32_t kTextSize = 500; /* 0x1F4: the longest text; its NUL is copied too */

    /* one row: a dialog, two controls of it, and the item the row shows */
    struct Row {
        int32_t dialog; /* +0 */
        int32_t ctrl;   /* +4 */
        int32_t ctrlB;  /* +8 */
        int32_t item;   /* +0xC: stored by WrapItem */
    };

    static CMenuItemList &Instance() { return s_instance; }
    static CMenuItemList s_instance; /* 0xA18278 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x562320 (thiscall, no arguments; ret 0): the static initializer's part: selected -1; count, rowCount and scroll 0 */
    void InitializeFields();

    /* 0x562540 (thiscall, no arguments; ret 0; returns true in al): count = 0 and selected = -1 */
    bool Reset();

    /* 0x5624C0 (thiscall, one stack argument: the index; ret 4): false when index >= count (signed). Otherwise the items after the index
     * move down one place (the ids and the first byte of each text only: the original does not move the rest of a text, kept as it is),
     * count goes down by one, the scroll position goes down by one when index is below it, and Refresh runs. Returns true. */
    bool RemoveAt(int32_t index);

    /* 0x5623F0 (thiscall, one stack argument: the item; ret 4; returns true in al): selected is the item when it is below count
     * (signed), else count - 1. */
    bool SetSelected(int32_t item);

    /* 0x562360 (thiscall, two stack arguments: the id and the text pointer; ret 8): false when count >= 200 or the text is longer than
     * 500 bytes. The id is stored at ids[count] before the length check (kept). Otherwise the text is copied with its NUL and count goes up.
     * Returns true. */
    bool Add(uint32_t id, const char *text);

    /* 0x562420 (thiscall, one stack argument: the scroll position; ret 4; returns true in al): every row (rowCount of them) is hidden,
     * the scroll position is clamped to 0..count-1 and stored, and then the word-wrap routine (WrapItem) runs for the
     * items from the scroll position down to 0 while its result is not below zero. */
    bool Refresh(int32_t scroll);

    /* 0x562560 (thiscall, two stack arguments: the row count and the rows; ret 8; al = 1 always): the rows in use (rowCount of them)
     * are hidden (SetControlVisibility(dialog, ctrl, false) and (dialog, ctrlB, false)), then count rows are copied from rows to
     * this->rows[0..count) and rowCount becomes count. Signed loops, as the original; the copy does not check against 4 rows. */
    bool SetRows(int32_t count, const Row *rows);

    /* the row i: the rows follow each other in 16-byte steps from +0 (the original does not check i against the four declared rows) */
    Row *RowAt(int32_t i) { return &rows[0] + i; }

    /* 0x562600 (thiscall, two stack arguments: the item index and the row index; ret 8): writes the item's text into the rows,
     * starting at the row (the row index goes down by one per line of the text) and returns the row index left; Refresh stops when
     * it is below zero. */
    int32_t WrapItem(int32_t item, int32_t row);

    Row      rows[4];                       /* +0x000 */
    char     texts[kMaxItems][kTextSize];   /* +0x040 */
    uint32_t ids[kMaxItems];                /* +0x186E0 */
    int32_t  selected;                      /* +0x18A00: -1 when none */
    int32_t  count;                         /* +0x18A04: the number of items (0..200) */
    int32_t  rowCount;                      /* +0x18A08: the number of rows in use */
    int32_t  scroll;                        /* +0x18A0C: the first item shown */
};

static_assert(offsetof(CMenuItemList, rows) == 0x000, "CMenuItemList::rows");
static_assert(offsetof(CMenuItemList, texts) == 0x040, "CMenuItemList::texts");
static_assert(offsetof(CMenuItemList, ids) == 0x186E0, "CMenuItemList::ids");
static_assert(offsetof(CMenuItemList, selected) == 0x18A00, "CMenuItemList::selected");
static_assert(offsetof(CMenuItemList, count) == 0x18A04, "CMenuItemList::count");
static_assert(offsetof(CMenuItemList, rowCount) == 0x18A08, "CMenuItemList::rowCount");
static_assert(offsetof(CMenuItemList, scroll) == 0x18A0C, "CMenuItemList::scroll");
static_assert(sizeof(CMenuItemList) == 0x18A10, "CMenuItemList size");

/* the hook entry points; the original addresses are in the comments */
int32_t CC_THISCALL S4R_CMenuItemList_WrapItem(CMenuItemList *self, int32_t item, int32_t row);     /* 0x562600 */
void CC_THISCALL S4R_CMenuItemList_InitializeFields(CMenuItemList *self);                      /* 0x562320 (ret 0) */
bool CC_THISCALL S4R_CMenuItemList_Reset(CMenuItemList *self);                                 /* 0x562540 */
bool CC_THISCALL S4R_CMenuItemList_RemoveAt(CMenuItemList *self, int32_t index);               /* 0x5624C0 */
bool CC_THISCALL S4R_CMenuItemList_Add(CMenuItemList *self, uint32_t id, const char *text);    /* 0x562360 */
bool CC_THISCALL S4R_CMenuItemList_Refresh(CMenuItemList *self, int32_t scroll);               /* 0x562420 */
bool CC_THISCALL S4R_CMenuItemList_SetRows(CMenuItemList *self, int32_t count, const CMenuItemList::Row *rows); /* 0x562560 */
bool CC_THISCALL S4R_CMenuItemList_SetSelected(CMenuItemList *self, int32_t item); /* 0x5623F0 */

#endif
