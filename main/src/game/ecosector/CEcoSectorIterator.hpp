/* game/CEcoSectorIterator.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTORITERATOR_HPP
#define S4R_CECOSECTORITERATOR_HPP

#include "msvc6.h"

/* CEcoSectorIterator.cpp */

/* the iterator over a player's sectors, 0x90 bytes each from 0x7D1BF0: a std::list<unsigned short> of
   sector ids with a cursor */
namespace game::ecosector {
/* node of the std::list in the iterator below */
struct SEcoListNode { SEcoListNode *next, *prev; uint16_t value; };

class CEcoSectorIterator {
public:
    void Reset(); /* 0x4b8b70 */
    int  Next();  /* 0x4b8b80: the next sector id; 0 at the end, which also rewinds */

    char          pad0[0x84];
    SEcoListNode *head;                  /* +0x84: the list's sentinel node */
    int           count;                 /* +0x88 */
    SEcoListNode *cursor;                /* +0x8C */
};
}

void CC_THISCALL S4R_CEcoSectorIterator_Reset(game::ecosector::CEcoSectorIterator *self);
int  CC_THISCALL S4R_CEcoSectorIterator_Next(game::ecosector::CEcoSectorIterator *self);
#endif
