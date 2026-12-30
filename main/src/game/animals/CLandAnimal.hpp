/* game/animals/CLandAnimal.hpp - the land animal (RTTI CLandAnimal, vtable 0x5C3558): the same 0xAC bytes as CAnimal,
   its constructor 0x417F30 (thiscall, four arguments: x, y, the kind's index, the object id). See s4.h. */
#ifndef S4R_CLANDANIMAL_HPP
#define S4R_CLANDANIMAL_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/animals/CAnimal.hpp"

namespace game {
namespace animals {

/* The virtual table 0x5C3558: CAnimal's with slots 0, 1, 2, 8, 9, 15 and 31 replaced. Every animal of the game is one. */
class CLandAnimal final : public CAnimal {
public:
    /* 0x417F30 (thiscall, four arguments): the animal's constructor, then the land animal's fields; the ring list of
       the animal is emptied (it is empty for a new object) */
    CLandAnimal(int x, int y, int kind, int id);
    /* 0x418060 (thiscall, one stack argument: the stream; ret 4; returns this): the land animal's load constructor. The animal's load
       (0x413470) first; its unwind action is the animal's destructor (0x413410), which runs as the base of this object. Then the
       version: from 1 on six dwords (+0x88, +0x8C, +0x90, +0x9C, +0xA0, +0xA4), +0xA8 = -1, +0x98 = +0x94 = 0; from 2 on the dword
       +0xA8 and a short whose low byte is the flag of the kind entry; from 3 on the dwords +0x98 and +0x94. Then the ring list is
       emptied, the task list is the ring list object (+0x58), the kind's tasks are added (AddKindTasks) and the kind entry is set
       (0x4183D0, CAnimal::SetKindEntry, rebuilt; called as a member). No throw. */
    explicit CLandAnimal(io::stream::TextReader &stream);
    /* 2: the body is 0x418000 (CAnimal's, inlined), the scalar deleting destructor 0x417FE0 */
    ~CLandAnimal() override = default;
    /* the memory is a block of the animal pool */
    static void operator delete(void *block);

    int SaveClassId() override { return GetClassWord(); }                        /* 0: 0x417FD0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override { Dump(stream); }      /* 1: 0x418230 */
    void ApplyDamage(int amount) override { ResetFlagsToState4(amount); }        /* 8: 0x419220 */
    void EntitySlot9(int value) override { RemoveFromManager(value); }           /* 9: 0x419240 */
    unsigned EntitySlot15() override { return GetRecordSize(); }                 /* 15: 0x419260 */
    /* 0x419240 (thiscall, one argument, unused): virtual slot 9 of the land animal: the animal (its id, the word at +8)
       leaves the animal manager (CAnimalManager::Remove) */
    void RemoveFromManager(int unused);

    /* 0x418F90 (thiscall, no arguments; ret 0): the animal's search of its surroundings. A bitmask over the players
       (one bit per player whose record's first dword differs from the kind's race, +0x14; 0xFF when the race is below 0)
       goes to 0x51CAE0 with the animal's position, the kind's search radius (+0x18) and 0xFF; the result is stored at +0x9C.
       Returns whether the result is not -1. */
    bool ScanPlayers();

    /* 0x419110 (thiscall, one argument: the cell index; ret 4): the state test of the cell for the kind's land type (+0x00):
       types 1..4 need the cell's type nibble 0x10 and the cell flag 4 clear; types 5..7 (and the other values) need only the
       type nibble 0x10; type 8 returns the cell flag bit 2; type 9 the inverted bit. */
    bool StateLookup(unsigned cell);

    /* 0x4190D0 (thiscall, one argument: the cell index; ret 4): the cell has no flag bit 0 and no object word */
    bool CellFree(unsigned cell);
    /* 0x4190A0 (thiscall, one argument: the cell index; ret 4): CellFree and StateLookup */
    bool CellFreeAndState(unsigned cell);
    /* 0x4191C0 (thiscall, one argument: the encoded position; ret 4): a neighbour (not the animal's own position) has an object */
    bool NeighbourHasObject(unsigned encPos);
    /* 0x419010 (thiscall, one argument: the encoded target; ret 4): the direction index of the target from the animal, or -1 */
    int TargetDirection(unsigned target);
    /* 0x4187D0 (thiscall, two arguments: x, y; ret 8): the cell of the 64-wide grid is feasible for the animal's kind */
    bool Feasible(int x, int y);
    /* 0x4187B0 (thiscall, no arguments; ret 0): Feasible at the animal's own cell */
    bool FeasibleHere();
    /* 0x418860 (thiscall, no arguments; ret 0): a random feasible direction of the six, or -1 */
    int ChooseFeasible();
    /* 0x418A70 (thiscall, no arguments; ret 0): a random free direction next to the target's base direction, or the base */
    int ChooseNearDirection();
    /* the cell index of an encoded position (x low word, y high word) on the grid of 0x6829A8 */
    unsigned EncodedToCell(unsigned encPos);

    /* 0x418BD0 (thiscall, no arguments; ret 0): the target search of the land animal; the direction index (0..5) or -1 */
    int TargetSearch();
    /* 0x418570 (thiscall, no arguments; ret 0): the per-tick lifecycle step of the land animal (CLandAnimal_Lifecycle.cpp) */
    void Lifecycle() override;                                                   /* 31 */
    /* 0x417FD0 (thiscall, no arguments; ret 0): virtual slot 0; the dword at 0x6276A0 */
    int GetClassWord();
    /* the dword that GetClassWord returns (the global at 0x6276A0; its meaning is not known) */
    static int &ClassWordValue() { return ::game::persistence::PersistentClassIds::landAnimal; }
    /* 0x419260 (thiscall, no arguments; ret 0): virtual slot 15; the record size, 0x18 */
    unsigned GetRecordSize();
    /* 0x419220 (thiscall, one argument, unused; ret 4): virtual slot 8; state 4 unless the state is 5 */
    void ResetFlagsToState4(int unused);
    /* 0x418230 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The animal's record (CAnimal::Dump,
       0x4135C0) first, then 3, the dwords +0x88, +0x8C, +0x90, +0x9C, +0xA0, +0xA4 and +0xA8, the count of the ring list (one
       byte, see CLandAnimal.cpp), the dwords +0x98 and +0x94. */
    void Dump(io::stream::TextWriter &os);
};

static_assert(sizeof(CLandAnimal) == 0xAC, "land animal size");

}
}

/* the hook entry */
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_Construct(game::animals::CLandAnimal *self, int x, int y, int kind, int id);
/* 0x418060 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor, see CLandAnimal::ConstructForLoad */
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_ConstructForLoad(game::animals::CLandAnimal *self, void *stream);
void CC_THISCALL S4R_CLandAnimal_RemoveFromManager(game::animals::CLandAnimal *self, int unused);
uint8_t CC_THISCALL S4R_CLandAnimal_ScanPlayers(game::animals::CLandAnimal *self);
uint8_t CC_THISCALL S4R_CLandAnimal_StateLookup(game::animals::CLandAnimal *self, unsigned cell);
uint8_t CC_THISCALL S4R_CLandAnimal_CellFree(game::animals::CLandAnimal *self, unsigned cell);
uint8_t CC_THISCALL S4R_CLandAnimal_CellFreeAndState(game::animals::CLandAnimal *self, unsigned cell);
uint8_t CC_THISCALL S4R_CLandAnimal_NeighbourHasObject(game::animals::CLandAnimal *self, unsigned encPos);
int CC_THISCALL S4R_CLandAnimal_TargetDirection(game::animals::CLandAnimal *self, unsigned target);
uint8_t CC_THISCALL S4R_CLandAnimal_Feasible(game::animals::CLandAnimal *self, int x, int y);
uint8_t CC_THISCALL S4R_CLandAnimal_FeasibleHere(game::animals::CLandAnimal *self);
int CC_THISCALL S4R_CLandAnimal_ChooseFeasible(game::animals::CLandAnimal *self);
int CC_THISCALL S4R_CLandAnimal_ChooseNearDirection(game::animals::CLandAnimal *self);
int CC_THISCALL S4R_CLandAnimal_TargetSearch(game::animals::CLandAnimal *self);
void CC_THISCALL S4R_CLandAnimal_Lifecycle(game::animals::CLandAnimal *self);
void CC_THISCALL S4R_CLandAnimal_Destruct(game::animals::CLandAnimal *self);
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_ScalarDeleting(game::animals::CLandAnimal *self, unsigned flags);
int CC_THISCALL S4R_CLandAnimal_GetClassWord(game::animals::CLandAnimal *self);
unsigned CC_THISCALL S4R_CLandAnimal_GetRecordSize(game::animals::CLandAnimal *self);
void CC_THISCALL S4R_CLandAnimal_ResetFlagsToState4(game::animals::CLandAnimal *self, int unused);
void CC_THISCALL S4R_CLandAnimal_Dump(game::animals::CLandAnimal *self, void *stream); /* 0x418230 */

namespace game {
namespace animals {
struct SearchList;   /* the direction list of the target search (CLandAnimal_Search.cpp) */
}
}
void CC_THISCALL S4R_SearchListClear(game::animals::SearchList *self);
void CC_THISCALL S4R_SearchListAdd(game::animals::SearchList *self, int direction);

#endif
