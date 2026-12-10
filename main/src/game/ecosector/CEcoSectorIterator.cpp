/* CEcoSectorIterator.cpp - CEcoSectorIterator (CEcoSectorIterator.hpp) */
#include "s4.h"
#include "game/ecosector/CEcoSectorIterator.hpp"
using game::ecosector::CEcoSectorIterator;
using game::ecosector::SEcoListNode;

static_assert(sizeof(CEcoSectorIterator) == 0x90, "iterator layout");

/* ------------------------------------------------------------------------ */
/* CEcoSectorIterator                                                        */
/* ------------------------------------------------------------------------ */

/* 0x4B8B70 */
void CEcoSectorIterator::Reset() { cursor = head->next; }

/* 0x4B8B80 */
int CEcoSectorIterator::Next()
{
    if (count != 0 && cursor != head) {
        SEcoListNode *cur = cursor;
        cursor            = cur->next;
        return cur->value;
    }
    cursor = head->next;
    return 0;
}

void CC_THISCALL S4R_CEcoSectorIterator_Reset(CEcoSectorIterator *self) { self->Reset(); }
int CC_THISCALL S4R_CEcoSectorIterator_Next(CEcoSectorIterator *self) { return self->Next(); }

