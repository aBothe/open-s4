/* CMenuItemList.cpp - the menu item list at 0xA18278 (see CMenuItemList.hpp): Reset (0x562540), RemoveAt (0x5624C0), Add (0x562360)
 * and Refresh (0x562420). Also the word-wrap routine 0x562600 (WrapItem) that Refresh calls. */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "CMenuItemList.hpp"
#include "engine/IGuiEngine.hpp"
#include "msvc6_crt.h"
#include "game/GuiStrings.hpp"

CMenuItemList CMenuItemList::s_instance;

/* 0x562320 (thiscall, no arguments; ret 0): the static initializer's part: selected -1; count, rowCount and scroll 0 */
void CMenuItemList::InitializeFields()
{
    selected = -1;
    count = 0;
    rowCount = 0;
    scroll = 0;
}

/* 0x562320 (thiscall, ret 0): the static initializer's call; nothing reads eax after it */
void CC_THISCALL S4R_CMenuItemList_InitializeFields(CMenuItemList *self) { self->InitializeFields(); }

/* 0x562540 (thiscall, no arguments; ret 0; al = 1): stores 0 at +0x18A04 and -1 at +0x18A00 */
bool CMenuItemList::Reset()
{
    count = 0;
    selected = -1;
    return true;
}

/* MSVCRT multibyte string functions (cdecl, through the import table) */
namespace {
unsigned char *MbsAdvance(const char *s, size_t count) { return crt_mbsninc(s, count); }
int MbsCompare(const char *a, const char *b, size_t count) { return crt_mbsncmp(a, b, count); }
char *MbsPrevious(const char *start, const char *current) { return crt_mbsdec(start, current); }
char *MbsNext(const char *current) { return crt_mbsinc(current); }

/* strcpy forward byte by byte; the source may overlap the destination from above, as with the original's rep movs */
void CopyText(char *to, const char *from)
{
    char c;
    do {
        c = *from++;
        *to++ = c;
    } while (c != '\0');
}
} /* namespace */

/* 0x562600 (thiscall, two stack arguments: the item index, the row index; ret 8). The item's text is cut into at most 4 lines: the
 * control of the starting row measures how much fits, the cut goes back to the last space. The lines are then put into the rows
 * from the starting row downwards in reverse order, so that the last line is in the starting row. Returns the next free row
 * (below zero when the rows ran out). */
int32_t CMenuItemList::WrapItem(int32_t item, int32_t row)
{
    const char *const space = game::GuiStrings::Space();
    char text[kTextSize];
    char lines[4][kTextSize];
    CopyText(text, texts[item]);

    Row *const start = RowAt(row);
    int32_t count = 0;
    int32_t left;
    do {
        engine::IGuiEngine::Current()->SetText(start->dialog, start->ctrl, text);
        left = engine::IGuiEngine::Current()->GetWrapPosition(start->dialog, start->ctrl);
        if (left > 0) {
            --left;
            char *cut = reinterpret_cast<char *>(MbsAdvance(text, left));
            if (cut > text) { /* unsigned */
                do {
                    if (MbsCompare(cut, space, 1) == 0)
                        break;
                    cut = MbsPrevious(text, cut);
                } while (cut > text);
            }
            if (MbsCompare(cut, space, 1) != 0)
                cut = reinterpret_cast<char *>(MbsAdvance(text, left)); /* no space: cut in the word */
            else
                cut = MbsNext(cut);
            const char saved = *cut;
            *cut = '\0';
            CopyText(lines[count], text);
            *cut = saved;
            if (row <= 0) { /* the last row: show the rest of the text there */
                engine::IGuiEngine::Current()->SetControlVisibility(start->dialog, start->ctrlB, false);
                engine::IGuiEngine::Current()->SetText(start->dialog, start->ctrl, cut);
            }
            CopyText(text, cut);
        } else {
            CopyText(lines[count], text);
        }
        ++count;
    } while (left >= 0 && count < 4);

    Row *target = start;
    for (int32_t k = 0; k < count; ++k) {
        const int32_t line = count - 1 - k;
        engine::IGuiEngine::Current()->SetText(target->dialog, target->ctrl, lines[line]);
        engine::IGuiEngine::Current()->SetControlVisibility(target->dialog, target->ctrl, true);
        engine::IGuiEngine::Current()->SetImages(target->dialog, target->ctrlB, static_cast<int>(ids[item]), 0);
        engine::IGuiEngine::Current()->SetControlVisibility(target->dialog, target->ctrlB, line == 0); /* the icon at the first line */
        target->item = item;
        --target;
        if (--row < 0)
            break;
    }
    return row;
}

int32_t CC_THISCALL S4R_CMenuItemList_WrapItem(CMenuItemList *self, int32_t item, int32_t row)
{
    int32_t result = self->WrapItem(item, row);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5624C0 (thiscall, one stack argument: the index; ret 4; al = 1 on the shifting path, al = 0 when index >= count) */
bool CMenuItemList::RemoveAt(int32_t index)
{
    if (index >= count) /* jl: a negative index passes, as in the original */
        return false;

    const int32_t last = count - 1;
    if (index < last) {
        const int32_t moves = last - index;
        for (int32_t k = 0; k < moves; ++k) {
            /* bug of the original kept: only the first byte of the next text moves; the rest of the text stays where it was */
            texts[index + k][0] = texts[index + k + 1][0];
            ids[index + k] = ids[index + k + 1];
        }
    }
    count = last;

    int32_t next = scroll;
    if (index < next) /* jge: the scroll position stays when index is not below it */
        --next;
    Refresh(next);
    return true;
}

/* 0x562360 (thiscall, two stack arguments: the id, the text pointer; ret 8; al = 1 on success, 0 when count >= 200 or the text is
 * longer than 500 bytes) */
bool CMenuItemList::Add(uint32_t id, const char *text)
{
    if (count >= kMaxItems) /* jge: signed */
        return false;
    ids[count] = id; /* stored before the length check, as in the original */

    uint32_t length = 0; /* repne scasb: the number of bytes before the NUL */
    while (text[length] != '\0')
        ++length;
    if (length > kTextSize) /* ja: unsigned */
        return false;

    /* the original copies length + 1 bytes (the NUL too). A text of exactly 500 bytes therefore writes 501 bytes: bug of the original kept;
     * the first byte of the next slot is overwritten by the NUL */
    __builtin_memcpy(texts[count], text, length + 1);
    ++count;
    return true;
}

/* 0x562420 (thiscall, one stack argument: the scroll position; ret 4; al = 1 always) */
bool CMenuItemList::Refresh(int32_t newScroll)
{
    /* the rows are hidden: SetControlVisibility(dialog, ctrl, false) and (dialog, ctrlB, false) for every row in use */
    for (int32_t i = 0; i < rowCount; ++i) {
        Row *row = RowAt(i);
        engine::IGuiEngine::Current()->SetControlVisibility(row->dialog, row->ctrl, false);
        engine::IGuiEngine::Current()->SetControlVisibility(row->dialog, row->ctrlB, false);
    }

    if (count == 0)
        return true;
    /* the scroll position: newScroll when it is below count (signed), clamped at 0, else count - 1 */
    if (newScroll >= count)
        scroll = count - 1;
    else
        scroll = newScroll < 0 ? 0 : newScroll;

    int32_t row = rowCount - 1;
    if (row < 0)
        return true;
    int32_t item = scroll;
    while (item >= 0) {
        row = WrapItem(item, row); /* the returned row index is the next call's argument, as in the listing */
        --item;
        if (row < 0)
            break;
    }
    return true;
}

/* 0x562560 (thiscall, two stack arguments: the row count and the rows; ret 8; al = 1 always) */
bool CMenuItemList::SetRows(int32_t count, const Row *newRows)
{
    for (int32_t i = 0; i < rowCount; ++i) {
        Row *row = RowAt(i);
        engine::IGuiEngine::Current()->SetControlVisibility(row->dialog, row->ctrl, false);
        engine::IGuiEngine::Current()->SetControlVisibility(row->dialog, row->ctrlB, false);
    }
    for (int32_t i = 0; i < count; ++i)
        *RowAt(i) = newRows[i];
    rowCount = count;
    return true;
}

/* the hook thunks (thiscall; the original's ret size is in each comment) */
bool CC_THISCALL S4R_CMenuItemList_SetRows(CMenuItemList *self, int32_t count, const CMenuItemList::Row *rows)
{
    bool result = self->SetRows(count, rows);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CMenuItemList_Reset(CMenuItemList *self)
{
    bool result = self->Reset();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CMenuItemList_RemoveAt(CMenuItemList *self, int32_t index)
{
    bool result = self->RemoveAt(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CMenuItemList_Add(CMenuItemList *self, uint32_t id, const char *text)
{
    bool result = self->Add(id, text);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CMenuItemList_Refresh(CMenuItemList *self, int32_t scroll)
{
    bool result = self->Refresh(scroll);
    S4R_NO_TAIL_JUMP();
    return result;
}
