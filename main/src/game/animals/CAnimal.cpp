/*
 * CAnimal.cpp - CAnimal (CAnimal.hpp): the constructor 0x413310, and the kind table count 0x586050.
 */
#include "s4.h"
#include "game/animals/CAnimal.hpp"

namespace game {
namespace animals {

#define ANIMAL_VTBL   ((void *)0x005C2F90)
#define GAME_OBJECT   (*(void **)0x00A32A1C)

/* 0x586050 (thiscall, one argument): (the entry at index of the table at +0x77C, minus 0x14) / 4 */
uint32_t KindTableCount(void *obj, int index)
{
    int table = *(int *)((char *)obj + 0x77C);
    uint32_t entry = *(uint32_t *)(table + 0x14 + index * 4);
    return (entry - 0x14U) >> 2;
}

/* 0x413310 (thiscall, four arguments) */
CAnimal *CAnimal::Construct(int x, int y, int kind, int id)
{
    MovingEntity::Construct(id);
    ((uint8_t *)this)[0x19] = (uint8_t)id;
    RingNode *node = (RingNode *)game_new(0x20);
    if (node != 0) {
        node->next = node;
        node->prev = node;
    }
    ring = node;
    ringCount = 0;
    vtbl = ANIMAL_VTBL;
    pos = y * 0x10000 + x; /* overwrites the byte stored above (kept as in the original) */
    flag = 0x80;
    word0C = (uint16_t)kind;
    field60 = 0;
    byte45 = 0;
    byte75 = 10;
    field7C = 0;
    field80 = -1;
    word26 = (uint16_t)KindTableCount(GAME_OBJECT, kind);
    return this;
}

}
}

/* the hook entries */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_Construct(game::animals::CAnimal *self, int x, int y, int kind, int id)
{
    return self->Construct(x, y, kind, id);
}

uint32_t CC_THISCALL S4R_KindTableCount(void *obj, int index)
{
    return game::animals::KindTableCount(obj, index);
}
