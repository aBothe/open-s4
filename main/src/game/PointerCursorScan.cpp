/* game/PointerCursorScan.cpp - 0x410A70, thiscall, ret 0.
 * Listing: push esi; mov esi,ecx; mov eax,[esi]; mov ecx,[esi+4]; cmp ecx,[eax+8]; jae end;
 * loop: mov edx,[esi+4]; push 1; mov ecx,[edx]; mov eax,[ecx]; call [eax+0xC] (predicate, thiscall, ret 4);
 * test al,al; jne end; mov eax,[esi+4]; mov ecx,[esi]; add eax,4; mov [esi+4],eax; mov edx,[ecx+8]; cmp eax,edx; jb loop;
 * end: pop esi; ret. The compares are unsigned. The end is read again on each step, as the listing does. */
#include "msvc6.h"
#include "game/PointerCursorScan.hpp"
#include "game/PointerCursor.hpp"

void CC_THISCALL S4R_ScanUntilPredicate_410A70(uint32_t *self)
{
    game::PointerCursor *scan = reinterpret_cast<game::PointerCursor *>(self);
    if (scan->cursor >= scan->range->last) {
        return;
    }
    for (;;) {
        game::PointerCursorElement **cursor = scan->cursor;
        if ((*cursor)->Matches(1) != 0) {
            return;
        }
        ++scan->cursor;
        if (scan->cursor >= scan->range->last) {
            return;
        }
    }
}
