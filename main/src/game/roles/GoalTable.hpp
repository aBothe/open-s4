/* game/roles/GoalTable.hpp - the goal table object at *0xA32A24 (guess: no RTTI class) and the goal table at 0x72E148,
   shared by the settler roles. See CHunterRole.cpp and CPioneerRole.cpp for their use. */
#ifndef S4R_GOALTABLE_HPP
#define S4R_GOALTABLE_HPP

#include "msvc6.h"
#include "game/RaceKind.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/SettlerTypeEntry.hpp"

/* GoalTable.cpp */

namespace game {
namespace roles {

class GoalTable {
public:
    /* the goal table at 0x72E148 (guess: no RTTI): 70 entries per settler kind, 44 bytes each, the role type byte first */
    static uint8_t *Table() { return reinterpret_cast<uint8_t *>(&SettlerTypeEntry::At(0)); }
    /* the goal table object: the pointer at 0xA32A24 */
    static GoalTable * &Current() { static GoalTable *value{}; return value; } /* 0xA32A24 */
    /* 0x4742F0 (thiscall, two arguments: the kind, the word; ret 8): the dword at 267 * kind + word of the table */
    static int Lookup(GoalTable *self, game::RaceKind kind, unsigned word);

    /* the goal table at 0x72E148 (guess: no RTTI): the 44-byte entry of a settler kind and its word at +0x0C */
    static SettlerTypeEntry *Entry(game::RaceKind kind, unsigned settlerType);

    /* the word at the given byte offset (0 or 2) of the words the entry points to (its pointer at +0x1C) */
    static uint16_t Word(const SettlerTypeEntry *entry, int offset);

    /* 0x44B460 (stdcall, two arguments: the object, the index; ret 8; ecx not read; the result in eax): the entry of the object's
       race and its word +0x0C (Entry); the pointer at the entry's +0x0C points to 8-byte records, and record index gives the signed
       offsets dx (+5) and dy (+6). The cell is (x - dx, y - dy) of the object's position (x the low word, y the high word); the
       result is the object id word of that cell in the object store (Landscape::ObjectStore). The name is a guess. */
    static uint16_t OffsetObjectId(game::simulation::ObjectBase *obj, unsigned index);

    /* the goal of a settler: the lookup (kind, word) goes to the settler's slot 0x70 as (result, word) */
    static void Send(game::simulation::ObjectBase *settler, game::RaceKind kind, uint16_t word);

    /* 0x454010 (thiscall, the settler; ret 0): the settler's own goal, Send with the kind (the low nibble of the byte
       at +0x20) and the word at +0x0C of the settler */
    static void SendOwnGoal(game::simulation::ObjectBase *settler);

    /* 0x454040 (thiscall, the settler in ecx, one argument: the index; ret 4): Send with the kind (the low nibble of byte +0x20),
       and the word at byte offset 2 * index of the settler's entry (Entry(kind, word at +0x0C)) */
    static void SendIndexed(game::simulation::ObjectBase *settler, unsigned index);

    /* 0x474150 (thiscall, no arguments; ret 0): the destructor body (GoalTable_Destruct.cpp): frees the lists the table's
       entries point to. An entry that equals row 0's entry of the same column is shared and freed once, with row 0. */
    void Destruct();

    static constexpr int kRows = 5;       /* one row of list pointers per RaceKind */
    static constexpr int kColumns = 267;

    int entries[1];     /* the table starts at the object (index = 267 * kind + word) */
};

}
}

/* the hook entry (thiscall, two arguments) */
int CC_THISCALL S4R_GoalTable_Lookup(game::roles::GoalTable *self, unsigned kind, unsigned word);

/* the hook entry of the destructor body (thiscall; ret 0) */
void CC_THISCALL S4R_GoalTable_Destruct(game::roles::GoalTable *self); /* 0x474150 */

/* 0x44B460 (stdcall, the object and the index; ret 8; ecx not read) */
uint32_t CC_STDCALL S4R_GoalTable_OffsetObjectId(game::simulation::ObjectBase *obj, unsigned index);

/* the hook entry (thiscall, the settler in ecx, no stack arguments) */
void CC_THISCALL S4R_GoalTable_SendOwnGoal(game::simulation::ObjectBase *settler);
/* 0x447160, 0x44C440 and 0x451960 (dark gardener, gardener and pioneer copies; ret 4, ecx not read): the same steps with
   the settler on the stack */
void CC_THISCALL S4R_GoalTable_SendOwnGoalStep(void *unused, game::simulation::ObjectBase *settler);

/* the hook entry (thiscall, the settler in ecx, one stack argument: the index) */
void CC_THISCALL S4R_GoalTable_SendIndexed(game::simulation::ObjectBase *settler, unsigned index);

#endif
