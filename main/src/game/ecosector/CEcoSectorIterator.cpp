/**
 * @file CEcoSectorIterator.cpp
 * @brief CEcoSectorIterator
 * @details
 *   CEcoSectorIterator (CEcoSectorIterator.hpp)
 */

/* CEcoSectorIterator.cpp - CEcoSectorIterator (CEcoSectorIterator.hpp) */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
using game::ecosector::CEcoSectorIterator;
using game::ecosector::SEcoListNode;

static_assert(sizeof(CEcoSectorIterator) == 0x90, "iterator layout");
static_assert(offsetof(CEcoSectorIterator, list) == 0x80, "list (alloc +0x80, head +0x84, size +0x88)");
static_assert(offsetof(CEcoSectorIterator, cursor) == 0x8C, "cursor");

/* ------------------------------------------------------------------------ */
/* CEcoSectorIterator                                                        */
/* ------------------------------------------------------------------------ */

/* 0x4B8B70 */
void CEcoSectorIterator::Reset() { cursor = list.head->next; }

/* 0x4B8B80 */
int CEcoSectorIterator::Next()
{
    if (list.size != 0 && cursor != list.head) {
        SEcoListNode *cur = cursor;
        cursor            = cur->next;
        return cur->value;
    }
    cursor = list.head->next;
    return 0;
}

void CC_THISCALL S4R_CEcoSectorIterator_Reset(CEcoSectorIterator *self) { self->Reset(); }
int CC_THISCALL S4R_CEcoSectorIterator_Next(CEcoSectorIterator *self) { return self->Next(); }

