/* GoalTable.cpp - GoalTable (GoalTable.hpp): 0x4742F0 (Lookup), and the goal helpers of the settler roles */
#include "s4.h"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"

namespace game {
namespace roles {

/* 0x4742F0 (thiscall, two arguments: the kind, the word; ret 8): 267 entries per kind (89 + 178 = 267 in the code) */
int GoalTable::Lookup(GoalTable *self, unsigned kind, unsigned word)
{
    return self->entries[ROLE_GOAL_LOOKUP_KIND * kind + word];
}

/* the entry of a settler kind and its word at +0x0C: 70 entries per kind, 44 bytes each */
uint8_t *GoalTable::Entry(unsigned kind, unsigned word0C)
{
    return (uint8_t *)ROLE_GOAL_TABLE + ROLE_GOAL_ENTRY_SIZE * (word0C + ROLE_GOAL_ENTRIES_KIND * kind);
}

uint16_t GoalTable::Word(uint8_t *entry, int offset)
{
    return *(uint16_t *)(*(uint8_t **)(entry + ROLE_GOAL_PTR_OFFSET) + offset);
}

void GoalTable::Send(game::simulation::ObjectBase *settler, unsigned kind, uint16_t word)
{
    int result = Lookup((GoalTable *)ROLE_GOAL_OBJECT, kind, word);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(settler, SETTLER_VT_GOAL))(settler, result, (int)word);
}

/* 0x454010 (thiscall, the settler; ret 0): the kind is the low nibble of the byte at +0x20, the word is the word at +0x0C */
void GoalTable::SendOwnGoal(game::simulation::ObjectBase *settler)
{
    Send(settler, settler->byte20 & 0xF, settler->word0C);
}

}
}

int CC_THISCALL S4R_GoalTable_Lookup(game::roles::GoalTable *self, unsigned kind, unsigned word)
{
    return game::roles::GoalTable::Lookup(self, kind, word);
}

void CC_THISCALL S4R_GoalTable_SendOwnGoal(game::simulation::ObjectBase *settler)
{
    game::roles::GoalTable::SendOwnGoal(settler);
}
