/* game/CEcoSector_Deque.cpp - the deque of one record of CEcoSector::Save (0x499C30), written as the original walks it.
 * The record is a msvc6::DequeRecord<unsigned short> (msvc6_deque.h): the begin iterator at +4 and the end iterator at +0x14.
 * Each element is written as a space, the value (as an int), a space. 0x478120 clears a 16-byte iterator (the original
 * default constructor, called through a function pointer); 0x478130 (pop) is not called by the save.
 */
#include "msvc6.h"
#include "io/stream/TextWriter.hpp"
#include "msvc6_deque.h"

/* the stream operators of MSVCP60 (see ObjectBase_Save.cpp) */

/* 0x478120 (thiscall, the iterator in ecx, no arguments): clears the 16 bytes */

/* one record's deque: the walk of CEcoSector::Save at 0x499FA0..0x49A08A. */
void S4R_SaveUShortDeque(io::stream::TextWriter &stream, msvc6::DequeRecord<uint16_t> *rec)
{
    msvc6::DequeIterator<uint16_t> it, end;
    S4R_DequeIteratorClear(&it);
    it = rec->begin;
    end = rec->end;
    if (it.cur == end.cur)
        return;
    do {
        stream << (char)(' ');
        stream << (int)(*it.cur);
        stream << (char)(' ');

        uint16_t *next = it.cur + 1;
        if (next == it.blockEnd)                    /* the block is done: the next block of the map */
            it.NextBlock();
        else
            it.cur = next;
    } while (it.cur != end.cur);
}
