/*
 * AnimalCreate.cpp - the creation of an animal (AnimalCreate.hpp): 0x417240.
 */
#include "s4.h"
#include "game/animals/AnimalCreate.hpp"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalKind.hpp"
#include "game/ObjectIds.hpp"

namespace game {
namespace animals {

/* 0x417240 (cdecl, three arguments) */
int CreateAnimal(int x, int y, int kind)
{
    int id = game::simulation::AllocObjectId();
    void *block = AllocBlock(0xAC);
    CLandAnimal *animal = 0;
    if (block != 0)
        animal = ((CLandAnimal *)block)->Construct(x, y, kind, id);
    if (animal != 0) {
        AddKindTasks(animal, kind);
        animal->SetKind(FindKind(kind));
    }
    return id;
}

}
}

/* the hook entry */
int CC_CDECL S4R_CreateAnimal(int x, int y, int kind)
{
    return game::animals::CreateAnimal(x, y, kind);
}
