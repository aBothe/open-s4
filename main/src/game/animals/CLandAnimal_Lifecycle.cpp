/*
 * game/animals/CLandAnimal_Lifecycle.cpp - CLandAnimal::Lifecycle (0x418570): the per-tick step of a land animal. It
 * counts the time on a cell marked with flag 4, lets a runaway animal look for players (ScanPlayers, 0x418F90) and
 * search a target (TargetSearch, 0x418BD0), picks a new move by the state lookup and a random roll, and removes the
 * animal when its counters run out (CAnimalManager::Remove, 0x415970, and a message to the logic object's sub-object).
 * The message is sent through the sub-object's virtual slot 4 (not rebuilt: its name is unknown).
 */
#include "s4.h"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalKind.hpp"
#include "game/animals/CAnimalManager.hpp"

namespace game {
namespace animals {

#define LIFE_CELL_FLAGS  GAME_VAR(uint8_t *, 0x00681CF0)   /* the cell flags: bit 0x04 = marked */
#define LIFE_MANAGER     ((CAnimalManager *)0x0068CDB8)     /* the animal manager object (CAnimalManager::Remove) */
#define LIFE_LOGIC       GAME_VAR(void *, 0x00A32A28)       /* the logic object; its +0x24 sub-object gets the message */

/* the lifecycle's random roll: the lower bound of the move-by-state branch (0x4CCC of 0x10000) and the upper one (0xB333) */
#define LIFE_ROLL_LOW    0x4CCC
#define LIFE_ROLL_HIGH   0xB333
/* the counter of the time in the cell (+0x98) after which the animal is removed */
#define LIFE_MAX_SAME    0x96

/* the message of a removed animal (type 0x40, subtype 0x45, the position, three zeros) to the logic object's sub-object */
static void LifeSendRemoved(unsigned pos)
{
    void *logic = LIFE_LOGIC;
    void *sub = *(void **)((uint8_t *)logic + 0x24);
    int x = (int)(pos & 0xFFFF);
    int y = (int)pos >> 16;
    ((void (CC_THISCALL *)(void *, int, int, int, int, int, int, int))VFUNC(sub, 4))(sub, 0x40, 0x45, x, y, 0, 0, 0);
}

/* 0x418570 (thiscall, no arguments; ret 0). */
void CLandAnimal::Lifecycle()
{
    /* state 4: SetState5 */
    if (field60 == 4) {
        SetState5();
        return;
    }

    unsigned cell = EncodedToCell(pos);
    bool marked = (LIFE_CELL_FLAGS[cell] & 4) != 0;
    uint16_t kindWord = *(uint16_t *)((uint8_t *)this + 0x0C);
    bool typeB = (kindWord == 2 || kindWord == 3);

    /* the counter of the time (+0x94): the marked cell resets it for the type-A animals, the unmarked for the type B */
    bool removed = false;
    if (!typeB) {
        if (!marked)
            field94 = 0;
        else {
            field94++;
            if (field94 > 0)
                removed = true;
        }
    } else {
        if (marked)
            field94 = 0;
        else {
            field94++;
            if (field94 > 0)
                removed = true;
        }
    }

    if (removed) {
        LIFE_MANAGER->Remove(*(uint16_t *)((uint8_t *)this + 8));
        LifeSendRemoved(pos);
        return;
    }

    /* the runaway kinds: the counter (+0x88) of the scan; a scan when the state is 3 or the counter is above 1 */
    AnimalKind *kind = (AnimalKind *)kindEntry;
    if (kind->runaway != 0) {
        int counter = field88 + 1;
        field88 = counter;
        if (field60 == 3 || counter > 1) {
            bool found = ScanPlayers();
            field88 = 0;
            field60 = found ? 3 : 2;
        }
        if (field60 == 3) {
            int d = TargetSearch();
            if (d >= 0) {
                SetState3(0);
                MoveTo((unsigned)d);
                return;
            }
        }
    }

    /* the move: the state lookup of the cell; without it a target search (a move to it, the counter +0x8C) */
    if (!StateLookup(EncodedToCell(pos))) {
        int d = TargetSearch();
        if (d >= 0) {
            SetState2AndMoveTo((unsigned)d);
            field8C++;
            return;
        }
    }

    /* the random roll: low -> state 1 with the flag 1; high -> a target search (a move, else the task 5); middle -> a task
       from 10..13 (the second roll of the generator) */
    uint32_t roll = AnimalNextRandom();
    if (roll < LIFE_ROLL_LOW) {
        SetState1(1);
    } else if (roll >= LIFE_ROLL_HIGH) {
        int d = TargetSearch();
        if (d >= 0) {
            SetState2AndMoveTo((unsigned)d);
            field8C++;
            return;
        }
        SetPendingAndTask(5);
    } else {
        SetPendingAndTask((int)((AnimalNextRandom() & 3) + 10));
    }

    /* the common tail: the position of the last tick (+0xA8) and the counter of its repetition (+0x98) */
    if (fieldA8 == (int)pos) {
        field98++;
        if (field98 > LIFE_MAX_SAME) {
            LIFE_MANAGER->Remove(*(uint16_t *)((uint8_t *)this + 8));
            fieldA8 = (int)pos;
            return;
        }
    } else {
        field98 = 0;
    }
    fieldA8 = (int)pos;
}

}
}

/* the hook entry (thiscall) */
void CC_THISCALL S4R_CLandAnimal_Lifecycle(game::animals::CLandAnimal *self) { self->Lifecycle(); }
