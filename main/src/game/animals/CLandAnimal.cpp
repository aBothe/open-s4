/*
 * CLandAnimal.cpp - CLandAnimal (CLandAnimal.hpp): the constructor 0x417F30.
 */
#include "s4.h"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalManager.hpp"

namespace game {
namespace animals {

#define LAND_ANIMAL_VTBL ((void *)0x005C3558)

/* 0x417F30 (thiscall, four arguments) */
CLandAnimal *CLandAnimal::Construct(int x, int y, int kind, int id)
{
    CAnimal::Construct(x, y, kind, id);
    fieldA8 = 0;
    vtbl = LAND_ANIMAL_VTBL;
    /* the ring list: every listed node is unlinked and freed (none for a new animal) */
    RingNode *sentinel = ring;
    RingNode *node = sentinel->next;
    while (node != sentinel) {
        RingNode *following = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        game_delete(node);
        ringCount--;
        node = following;
    }
    field8C = 0;
    field90 = 0;
    field88 = 0;
    field94 = 0;
    field98 = 0;
    field9C = 0;
    field58 = (uint8_t *)this + 0x64;
    fieldA4 = -1;
    return this;
}

/* 0x419240 (thiscall, one argument, unused): virtual slot 9, removes the animal from the manager at 0x68CDB8 by its id
   (the word at +8) */
void CLandAnimal::RemoveFromManager(int unused)
{
    (void)unused;
    CAnimalManager *manager = (CAnimalManager *)0x0068CDB8;
    manager->Remove(*(uint16_t *)((uint8_t *)this + 8));
}

}
}

/* the hook entries */
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_Construct(game::animals::CLandAnimal *self, int x, int y, int kind, int id)
{
    return self->Construct(x, y, kind, id);
}

void CC_THISCALL S4R_CLandAnimal_RemoveFromManager(game::animals::CLandAnimal *self, int unused)
{
    self->RemoveFromManager(unused);
}
