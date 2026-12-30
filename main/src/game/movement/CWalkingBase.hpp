/* game/movement/CWalkingBase.hpp - CWalkingBase (RTTI, vtable 0x5F937C): the walker methods shared by the four kinds, see CWalking.hpp */
#ifndef S4R_CWALKINGBASE_HPP
#define S4R_CWALKINGBASE_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalking.cpp (the bodies of the methods below; the file holds the base class's code) */

namespace game {
namespace movement {

/* CWalkingBase: the implementation of the slots 0 to 13, 15 to 17 of the walker vtables (the four kinds override some of them).
   The vtable 0x5F937C has Kind (slot 15) as the pure virtual: the class is abstract. Every method is virtual in the exe's order,
   so a call through CWalking dispatches as the original's vtable did. The non-virtual methods (AttachTo, DestroyBase, SpreadJob,
   GoalCheck) are called directly by the original. */
class CWalkingBase : public CWalking {
public:
    /* the common constructor part: the kind and the argument are CWalking's */
    CWalkingBase(int kind, int arg) : CWalking(kind, arg) {}

    /* slot 14 (0x523820 is its deleting destructor, thiscall, one argument; ret 4): runs the destructor (DestroyBase, the job list
       is left), then frees the object when bit 0 of flags is set. Returns this. */
    virtual ~CWalkingBase();
    void *DeletingDestructor(int flags);

    /* slot 0 (0x525A00): the debug dump of the walker's fields, see CWalking_Dump.cpp */
    void Dump(io::stream::TextWriter &os) override;
    /* slot 1 (0x523AA0) */
    void SetFlagsAndAttach(CWalking *target, int flags) override;
    /* slot 2 (0x523A20): the goal and its cell; returns the goal in eax */
    int SetPosition(game::map::MapPosition pos, int flags) override;
    /* slot 3 (0x523EA0): the state machine, see CWalking_Walk.cpp */
    int Walk(game::map::MapPosition pos) override;
    /* slot 4 (0x524700): the neighbour scan, see CWalking_Scan.cpp */
    int Scan(game::map::MapPosition pos, int b) override;
    /* slot 5 (0x523940): 1 when the cell's blocked bit (bit 0 of the byte at 0x681CF0) is clear */
    int CellFlagClear(int cell) override;
    /* slot 6 (0x523960): 1 when the cell is blocked (bit 0 of 0x681CF0) or its word at 0x681E08 is 0 */
    int CellClosed(int cell) override;
    /* slot 7 (0x5239A0): the sector of the TileRecord of the walker index (the record number is the word at 0x9A4124[index]) */
    int RecordValue(int index) override;
    /* slot 8 (0x524CC0): the next position (+0x2C) while the state is 6 or 9, -1 otherwise; the int is the packed position */
    int PendingNextPos() const override;
    /* slot 9 (0x524D00): see CWalking.hpp; the third argument is not read */
    int NextStep(int from, int to, int unused) override;
    /* slot 10 (0x523AD0) */
    void SetCurrent(game::map::MapPosition pos, int flags) override;
    /* slot 11 (0x524BC0): the goal position (+0x10) as the packed int */
    int Goal() override;
    /* slot 12 (0x523840): takes the walker out of its job list; returns the new head */
    CWalking *Detach() override;
    /* slot 13 (0x524BD0): the state dependent value; the argument is not read */
    int Priority(int unused) override;
    /* slot 16 (0x5239D0): the record number of a walker index (the word at 0x9A4124) */
    int RecordIndex(int index) override;
    /* slot 17 (0x523A00): the search wrapper, see CWalking_Search.cpp */
    int Search(int start, int goal, uint8_t *out) override;
    /* slot 15 is pure in this class (every kind of walker has its own Kind) */
    int Kind() override = 0;

    /* 0x5238E0 (thiscall, one argument): make this walker a member of the job list of target, after target */
    void AttachTo(CWalking *target);
    /* 0x5237A0 (fastcall): the base destructor's work: detaches the walker from its job list */
    void DestroyBase();
    /* 0x523B20 (thiscall, two arguments: center, flags; ret 8). The name is a guess. See CWalking.cpp */
    void SpreadJob(int center, int flags);
    /* 0x523C90 (thiscall, one argument: pos; ret 4): CWalkingBase::GoalCheck, the state from the goal's record values */
    void GoalCheck(game::map::MapPosition pos);
};

}
}

/* the hooks of the CWalkingBase members (the exe's function entries; each calls the member qualified, so an override is not used) */
CC_FASTCALL game::movement::CWalking *S4R_CWalkingBase_Detach(game::movement::CWalking *self);
CC_THISCALL void S4R_CWalkingBase_AttachTo(game::movement::CWalking *self, game::movement::CWalking *target);
CC_FASTCALL void S4R_CWalkingBase_DestroyBase(game::movement::CWalking *self);
CC_THISCALL void *S4R_CWalkingBase_DeletingDestructor(game::movement::CWalking *self, int flags);
CC_THISCALL int S4R_CWalkingBase_SetPosition(game::movement::CWalking *self, int pos, int flags);
CC_THISCALL void S4R_CWalkingBase_SpreadJob(game::movement::CWalking *self, int center, int flags);
CC_THISCALL void S4R_CWalkingBase_GoalCheck(game::movement::CWalking *self, int pos);
CC_THISCALL int S4R_CWalkingBase_Walk(game::movement::CWalking *self, int pos);
CC_THISCALL void S4R_CWalkingBase_SetFlagsAndAttach(game::movement::CWalking *self, game::movement::CWalking *target, int flags);
CC_THISCALL void S4R_CWalkingBase_SetCurrent(game::movement::CWalking *self, int pos, int flags);
CC_THISCALL int S4R_CWalkingBase_Scan(game::movement::CWalking *self, int pos, int b);
CC_THISCALL void S4R_CWalkingBase_Dump(game::movement::CWalking *self, io::stream::TextWriter *os);
CC_THISCALL int S4R_CWalkingBase_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out);
CC_THISCALL int S4R_CWalkingBase_CellFlagClear(game::movement::CWalking *self, int cell);
CC_THISCALL int S4R_CWalkingBase_CellClosed(game::movement::CWalking *self, int cell);
CC_THISCALL int S4R_CWalkingBase_RecordValue(game::movement::CWalking *self, int index);
CC_THISCALL int S4R_CWalkingBase_RecordIndex(game::movement::CWalking *self, int index);
CC_THISCALL int S4R_CWalkingBase_Goal(game::movement::CWalking *self);
CC_THISCALL int S4R_CWalkingBase_ArgLowNibble(game::movement::CWalking *self);
CC_THISCALL int S4R_CWalkingBase_PendingNextPos(game::movement::CWalking *self);
CC_THISCALL int S4R_CWalkingBase_Priority(game::movement::CWalking *self, int unused);
CC_THISCALL int S4R_CWalkingBase_NextStep(game::movement::CWalking *self, int from, int to, int unused);

#endif
