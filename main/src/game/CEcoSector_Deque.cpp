/* game/CEcoSector_Deque.cpp - the deque of one record of CEcoSector::Save (0x499C30), written as the original walks it.
 * The record holds two 16-byte iterators of a std::deque<unsigned short> in the MSVC6 layout (0x1000-byte blocks):
 * the begin iterator at +4 and the end iterator at +0x14. A walk word is: [0] the block, [1] the end of the block,
 * [2] the current element, [3] the cursor in the block map (the next map entry is 4 bytes on, its block is 0x1000 bytes).
 * Each element is written as a space, the value (as an int), a space. 0x478120 clears a 16-byte iterator (the original
 * default constructor, called through a function pointer); 0x478130 (pop) is not called by the save.
 */
#include "s4.h"

/* the stream operators of MSVCP60 (see ObjectBase_Save.cpp) */
#define SAVE_CHAR(stream, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((stream), (c))
#define SAVE_INT(stream, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((stream), (int)(v))

/* 0x478120 (thiscall, the iterator in ecx, no arguments): clears the 16 bytes */
#define CLEAR_ITERATOR(it)      ((void (CC_THISCALL *)(void *))0x00478120)((it))

/* one record's deque: the walk of CEcoSector::Save at 0x499FA0..0x49A08A. rec is the record (its +4 and +0x14 words). */
void S4R_SaveUShortDeque(void *stream, unsigned *rec)
{
    unsigned it[4], end[4];
    CLEAR_ITERATOR(it);
    for (int i = 0; i < 4; i++) {
        it[i] = rec[1 + i];     /* +4 .. +0x10: the begin iterator */
        end[i] = rec[5 + i];    /* +0x14 .. +0x20: the end iterator */
    }
    if (it[2] == end[2])
        return;
    do {
        SAVE_CHAR(stream, ' ');
        SAVE_INT(stream, *(uint16_t *)(uintptr_t)it[2]);
        SAVE_CHAR(stream, ' ');

        unsigned next = it[2] + 2;
        if (next == it[1]) {                        /* the block is done: the next block of the map */
            it[3] += 4;
            it[0] = *(unsigned *)(uintptr_t)it[3];
            it[2] = it[0];
            it[1] = it[0] + 0x1000;
        } else {
            it[2] = next;
        }
    } while (it[2] != end[2]);
}
