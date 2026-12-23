/* CMenuItemList.cpp - the menu item list at 0xA18278 (see CMenuItemList.hpp): Reset (0x562540), RemoveAt (0x5624C0), Add (0x562360)
 * and Refresh (0x562420). The word-wrap routine 0x562600 that Refresh calls is not rebuilt and is called at its address. */
#include "s4.h"
#include "CMenuItemList.hpp"
#include "engine/IGuiEngine.hpp"

/* 0x562540 (thiscall, no arguments; ret 0; al = 1): stores 0 at +0x18A04 and -1 at +0x18A00 */
bool CMenuItemList::Reset()
{
    count = 0;
    selected = -1;
    return true;
}

/* 0x562600 (thiscall, two stack arguments: the item index, the row index; ret 8; not rebuilt). The first argument indexes the texts,
 * the second addresses the rows (this + 16 * row). The result is kept in eax and tested for a sign by Refresh. */
int32_t CMenuItemList::WrapItem(int32_t item, int32_t row)
{
    return ((int32_t(CC_THISCALL *)(void *, int32_t, int32_t))0x00562600)(this, item, row);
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

/* the hook thunks (thiscall; the original's ret size is in each comment) */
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
