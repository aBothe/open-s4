/**
 * @file GoalTable.cpp
 * @brief GoalTable (guess: no RTTI; the goal table object at *0xA32A24, the entries at 0x72E148)
 * @details
 *   `src/game/roles/GoalTable.cpp` (with `GoalTable.hpp`)
 *   the goal lookup and sends: Lookup (0x4742F0, hooked), SendOwnGoal (0x454010, hooked), SendIndexed (0x454040, hooked: the goal with the word at byte offset 2 * index of the settler's entry). Boundary (original): the settler's slot 0x70 (called with the result and the word). Checked: checkrets 2141 hooks, 0 mismatches; dark-test seed 6/6 IDENTICAL with SendIndexed skipped and on (the test may not reach it).
 */

/* GoalTable.cpp - GoalTable (GoalTable.hpp): 0x4742F0 (Lookup), and the goal helpers of the settler roles */
#include "s4.h"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/map/Landscape.hpp"

namespace game {
namespace roles {

/* 0x4742F0 (thiscall, two arguments: the kind, the word; ret 8): 267 entries per kind (89 + 178 = 267 in the code) */
int GoalTable::Lookup(GoalTable *self, game::RaceKind kind, unsigned word)
{
    return self->entries[ROLE_GOAL_LOOKUP_KIND * static_cast<unsigned>(kind) + word];
}

/* the entry of a settler kind and its word at +0x0C: 70 entries per kind, 44 bytes each */
uint8_t *GoalTable::Entry(game::RaceKind kind, unsigned settlerType)
{
    return reinterpret_cast<uint8_t *>(&SettlerTypeEntry::At(settlerType + ROLE_GOAL_ENTRIES_KIND * static_cast<unsigned>(kind)));
}

uint16_t GoalTable::Word(uint8_t *entry, int offset)
{
    return *(uint16_t *)(*(uint8_t **)(entry + ROLE_GOAL_PTR_OFFSET) + offset);
}

/* 0x44B460 (stdcall, object and index; ret 8; ecx not read): the object id word on the cell at the record's offset, see the header */
uint16_t GoalTable::OffsetObjectId(game::simulation::ObjectBase *obj, unsigned index)
{
    uint8_t *entry = Entry(obj->Race(), obj->type);
    const uint8_t *records = *reinterpret_cast<const uint8_t *const *>(entry + 0x0C);
    const int8_t dx = static_cast<int8_t>(records[8 * index + 5]);
    const int8_t dy = static_cast<int8_t>(records[8 * index + 6]);
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
    const int x = static_cast<int>(pos & 0xFFFFu);
    const int y = static_cast<int>(static_cast<int32_t>(pos) >> 16);
    const int cell = (y - dy) * static_cast<int>(game::map::Landscape::Get().Size()) + (x - dx);
    return game::map::Landscape::Get().ObjectStore()[cell];
}


void GoalTable::Send(game::simulation::ObjectBase *settler, game::RaceKind kind, uint16_t word)
{
    int result = Lookup(GoalTable::Current(), kind, word);
    settler->CallSetGoal(result, word); /* vtable slot 28 (SETTLER_VT_GOAL), virtual: the settler's SetGoal */
}

/* 0x454010 (thiscall, the settler; ret 0): the kind is the low nibble of the byte at +0x20, the word is the word at +0x0C */
void GoalTable::SendOwnGoal(game::simulation::ObjectBase *settler)
{
    Send(settler, settler->Race(), settler->type);
}

/* 0x454040 (thiscall, the settler in ecx, one argument: the index; ret 4): the kind is the low nibble of byte +0x20; the
   word is the one at byte offset 2 * index of the entry of (kind, word at +0x0C); the goal is sent with that word */
void GoalTable::SendIndexed(game::simulation::ObjectBase *settler, unsigned index)
{
    const game::RaceKind kind = settler->Race();
    uint8_t *entry = Entry(kind, settler->type);
    Send(settler, kind, Word(entry, static_cast<int>(index * 2)));
}

}
}

uint32_t CC_STDCALL S4R_GoalTable_OffsetObjectId(game::simulation::ObjectBase *obj, unsigned index)
{
    const uint32_t result = game::roles::GoalTable::OffsetObjectId(obj, index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_GoalTable_Lookup(game::roles::GoalTable *self, unsigned kind, unsigned word)
{
    return game::roles::GoalTable::Lookup(self, static_cast<game::RaceKind>(kind), word);
}

void CC_THISCALL S4R_GoalTable_SendOwnGoal(game::simulation::ObjectBase *settler)
{
    game::roles::GoalTable::SendOwnGoal(settler);
}

void CC_THISCALL S4R_GoalTable_SendIndexed(game::simulation::ObjectBase *settler, unsigned index)
{
    game::roles::GoalTable::SendIndexed(settler, index);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

void CC_THISCALL S4R_GoalTable_SendOwnGoalStep(void *, game::simulation::ObjectBase *settler)
{
    game::roles::GoalTable::SendOwnGoal(settler);
}
