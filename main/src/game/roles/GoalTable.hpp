/* game/roles/GoalTable.hpp - the goal table object at *0xA32A24 (guess: no RTTI class) and the goal table at 0x72E148,
   shared by the settler roles. See CHunterRole.cpp and CPioneerRole.cpp for their use. */
#ifndef S4R_GOALTABLE_HPP
#define S4R_GOALTABLE_HPP

#include "msvc6.h"
#include "game/RaceKind.hpp"
#include "game/objects/ObjectBase.hpp"

/* GoalTable.cpp */

namespace game {
namespace roles {

class GoalTable {
public:
    /* 0x4742F0 (thiscall, two arguments: the kind, the word; ret 8): the dword at 267 * kind + word of the table */
    static int Lookup(GoalTable *self, game::RaceKind kind, unsigned word);

    /* the goal table at 0x72E148 (guess: no RTTI): the 44-byte entry of a settler kind and its word at +0x0C */
    static uint8_t *Entry(game::RaceKind kind, unsigned word0C);

    /* the word at the given byte offset (0 or 2) of the words the entry points to (its pointer at +0x1C) */
    static uint16_t Word(uint8_t *entry, int offset);

    /* the goal of a settler: the lookup (kind, word) goes to the settler's slot 0x70 as (result, word) */
    static void Send(game::simulation::ObjectBase *settler, game::RaceKind kind, uint16_t word);

    /* 0x454010 (thiscall, the settler; ret 0): the settler's own goal, Send with the kind (the low nibble of the byte
       at +0x20) and the word at +0x0C of the settler */
    static void SendOwnGoal(game::simulation::ObjectBase *settler);

    /* 0x454040 (thiscall, the settler in ecx, one argument: the index; ret 4): Send with the kind (the low nibble of byte +0x20),
       and the word at byte offset 2 * index of the settler's entry (Entry(kind, word at +0x0C)) */
    static void SendIndexed(game::simulation::ObjectBase *settler, unsigned index);

    int entries[1];     /* the table starts at the object (index = 267 * kind + word) */
};

}
}

/* the hook entry (thiscall, two arguments) */
int CC_THISCALL S4R_GoalTable_Lookup(game::roles::GoalTable *self, unsigned kind, unsigned word);

/* the hook entry (thiscall, the settler in ecx, no stack arguments) */
void CC_THISCALL S4R_GoalTable_SendOwnGoal(game::simulation::ObjectBase *settler);
/* 0x447160, 0x44C440 and 0x451960 (dark gardener, gardener and pioneer copies; ret 4, ecx not read): the same steps with
   the settler on the stack */
void CC_THISCALL S4R_GoalTable_SendOwnGoalStep(void *unused, game::simulation::ObjectBase *settler);

/* the hook entry (thiscall, the settler in ecx, one stack argument: the index) */
void CC_THISCALL S4R_GoalTable_SendIndexed(game::simulation::ObjectBase *settler, unsigned index);

#endif
