/* CEcoSector.cpp - CEcoSector (CEcoSector.hpp): the settlers of a sector, in lists per slot */
#include "s4.h"

#define g_objects ((char **)0x00738A4C) /* object table, index = object id */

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
    char *obj = (char *)CMapObject::Valid(id);
    *(uint16_t *)(obj + 0x28) = 0;
    unsigned head = slotHead[slot];
    if (head)
        *(uint16_t *)(g_objects[head] + 0x28) = (uint16_t)id;
    *(uint16_t *)(obj + 0x2A) = (uint16_t)head;
    slotHead[slot] = (uint16_t)id;
    *(unsigned *)(obj + 0x14) |= 0x40;
}

/* 0x49A7E0 (ret 4) */
void CEcoSector::Remove(unsigned id)
{
    char    *obj  = g_objects[id];
    uint16_t prev = *(uint16_t *)(obj + 0x28), next = *(uint16_t *)(obj + 0x2A);
    if (prev)
        *(uint16_t *)(g_objects[prev] + 0x2A) = next;
    else
        slotHead[*(uint16_t *)(obj + 0xC)] = next;
    if (next)
        *(uint16_t *)(g_objects[next] + 0x28) = prev;
    *(uint16_t *)(obj + 0x2A) = 0;
    *(uint16_t *)(obj + 0x28) = 0;
    *(unsigned *)(obj + 0x14) &= ~0x40u;
}

int CC_THISCALL S4R_CEcoSector_FirstId(CEcoSector *self, int slot) { return self->FirstId(slot); }
void CC_THISCALL S4R_CEcoSector_Push(CEcoSector *self, int slot, unsigned id) { self->Push(slot, id); }
void CC_THISCALL S4R_CEcoSector_Remove(CEcoSector *self, unsigned id) { self->Remove(id); }

