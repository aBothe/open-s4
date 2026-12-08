/* CEcoSector.cpp - CEcoSector (CEcoSector.hpp): the settlers of a sector, in lists per slot */
#include "s4.h"

static_assert(offsetof(CEcoSector, owner) == 0x12, "CEcoSector layout");
static_assert(offsetof(CEcoSector, slotHead) == 0xAA, "CEcoSector layout");

/* ------------------------------------------------------------------------ */
/* CEcoSector                                                                */
/* ------------------------------------------------------------------------ */

/* 0x49A7C0 (ret 4) */
int CEcoSector::FirstId(int slot) { return slotHead[slot]; }

/* 0x49A730 (ret 8).
   bug of the original kept: an invalid object gives a null pointer which is written through */
void CEcoSector::Push(int slot, unsigned id)
{
    MovingEntity *obj = (MovingEntity *)CMapObject::Valid(id);
    obj->previousSectorListId = 0;
    unsigned head = slotHead[slot];
    if (head)
        ((MovingEntity *)g_objects[head])->previousSectorListId = (uint16_t)id;
    obj->nextSectorListId = (uint16_t)head;
    slotHead[slot] = (uint16_t)id;
    obj->field14 = (int)((uint32_t)obj->field14 | 0x40u);
}

/* 0x49A7E0 (ret 4) */
void CEcoSector::Remove(unsigned id)
{
    MovingEntity *obj = (MovingEntity *)g_objects[id];
    uint16_t prev = obj->previousSectorListId, next = obj->nextSectorListId;
    if (prev)
        ((MovingEntity *)g_objects[prev])->nextSectorListId = next;
    else
        slotHead[obj->word0C] = next;
    if (next)
        ((MovingEntity *)g_objects[next])->previousSectorListId = prev;
    obj->nextSectorListId = 0;
    obj->previousSectorListId = 0;
    obj->field14 = (int)((uint32_t)obj->field14 & ~0x40u);
}

int CC_THISCALL S4R_CEcoSector_FirstId(CEcoSector *self, int slot) { return self->FirstId(slot); }
void CC_THISCALL S4R_CEcoSector_Push(CEcoSector *self, int slot, unsigned id) { self->Push(slot, id); }
void CC_THISCALL S4R_CEcoSector_Remove(CEcoSector *self, unsigned id) { self->Remove(id); }

