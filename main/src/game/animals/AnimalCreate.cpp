/**
 * @file AnimalCreate.cpp
 * @brief CreateAnimal (0x417240, the animal creation: id, block, constructor, tasks, statistics)
 * @details
 *   Installed. Earlier it changed the simulation (the random counter off by 6 from tick 50 of Romans 1), probably the same table-access problem fixed with `GAME_VAR` (see the random start row; not isolated). Checked: Romans 1 seed trace identical with and without it (7 of 7 lines, `seedrun.ps1 -Skip animals::CreateAnimal`). The statistics method CAnimal::SetKind (0x418910) is installed too: the same trace check (7 of 7 lines, `-Skip "CAnimal::SetKind"`).
 */

/*
 * AnimalCreate.cpp - the creation of an animal (AnimalCreate.hpp): 0x417240.
 */
#include "s4.h"
#include "game/animals/AnimalCreate.hpp"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game {
namespace animals {

/* 0x417240 (cdecl, three arguments) */
int CreateAnimal(int x, int y, int kind)
{
    int id = game::simulation::CObjectList::Instance().AllocId();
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
