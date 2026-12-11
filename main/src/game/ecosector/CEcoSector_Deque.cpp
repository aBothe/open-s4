/* game/CEcoSector_Deque.cpp - the deque of one record of CEcoSector::Save (0x499C30), written as the original walks it.
 * The record is a msvc6::DequeRecord<unsigned short> (msvc6_deque.h): the begin iterator at +4 and the end iterator at +0x14.
 * Each element is written as a space, the value (as an int), a space. 0x478120 clears a 16-byte iterator (the original
 * default constructor, called through a function pointer); 0x478130 (pop) is not called by the save.
 */
#include "s4.h"
#include "msvc6_deque.h"

/* the stream operators of MSVCP60 (see ObjectBase_Save.cpp) */
#define SAVE_CHAR(stream, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((stream), (c))
#define SAVE_INT(stream, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((stream), (int)(v))

/* 0x478120 (thiscall, the iterator in ecx, no arguments): clears the 16 bytes */
#define CLEAR_ITERATOR(it)      ((void (CC_THISCALL *)(void *))0x00478120)((it))

/* one record's deque: the walk of CEcoSector::Save at 0x499FA0..0x49A08A. */
void S4R_SaveUShortDeque(void *stream, msvc6::DequeRecord<uint16_t> *rec)
{
    msvc6::DequeIterator<uint16_t> it, end;
    CLEAR_ITERATOR(&it);
    it = rec->begin;
    end = rec->end;
    if (it.cur == end.cur)
        return;
    do {
        SAVE_CHAR(stream, ' ');
        SAVE_INT(stream, *it.cur);
        SAVE_CHAR(stream, ' ');

        uint16_t *next = it.cur + 1;
        if (next == it.blockEnd)                    /* the block is done: the next block of the map */
            it.NextBlock();
        else
            it.cur = next;
    } while (it.cur != end.cur);
}
