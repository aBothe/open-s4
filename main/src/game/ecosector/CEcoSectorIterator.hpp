/* game/CEcoSectorIterator.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTORITERATOR_HPP
#define S4R_CECOSECTORITERATOR_HPP

#include "msvc6.h"
#include "msvc6_list.h"

/* CEcoSectorIterator.cpp */

/* the iterator over a player's sectors, 0x90 bytes each from 0x7D1BF0: a std::list<unsigned short> of
   sector ids (msvc6::List at +0x80: the allocator byte, the head at +0x84, the size at +0x88) with a cursor at +0x8C */
namespace game::ecosector {
/* node of the list: the msvc6 node of an element of 2 bytes (next, prev, value at +8; 0x0C bytes, as the original's node) */
using SEcoListNode = msvc6::ListNode<uint16_t>;

class CEcoSectorIterator {
public:
    void Reset(); /* 0x4b8b70 */
    int  Next();  /* 0x4b8b80: the next sector id; 0 at the end, which also rewinds */

    char                  pad0[0x80];
    msvc6::List<uint16_t> list;          /* +0x80: the list of sector ids (list.head is the sentinel, list.size the count) */
    SEcoListNode         *cursor;        /* +0x8C */
};
}

void CC_THISCALL S4R_CEcoSectorIterator_Reset(game::ecosector::CEcoSectorIterator *self);
int  CC_THISCALL S4R_CEcoSectorIterator_Next(game::ecosector::CEcoSectorIterator *self);
#endif
