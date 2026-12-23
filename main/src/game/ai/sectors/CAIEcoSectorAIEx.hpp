/* game/ai/CAIEcoSectorAIEx.hpp - CAIEcoSectorAIEx (vtable 0x5F6108; the RTTI name "CAIEcoSectorAIEx" is in the exe): the AI
   of one eco sector of a player. It holds an eco sector id (+4), its player (+8), a list of 16-byte items (+0x1C, +0x20,
   +0x24: begin, end, capacity) and two owned objects: +0x28 (released with flag 1 by the body) and +0x2C (run by Execute
   and released by the body). Its pool at 0x7D2938 keeps free slots in a list (the slot's +8 is the next one).
   Rebuilt: the two virtual slots. Slot 0 (0x507DA0) is the deleting destructor: it runs the body (0x507BA0, kept as a
   call) and returns the object's slot to the pool. Slot 1 (0x507C60) is Execute: when the eco sector belongs to the
   player (0x509790, kept as a call) it writes the sync trace line before and after the run of the object at +0x2C.
   Both slots are stdcall with the object on the stack (ret 4). The field names are guesses from the code.
   The class has no base. Namespace game::ai. */
#ifndef S4R_CAIECOSECTORAIEX_HPP
#define S4R_CAIECOSECTORAIEX_HPP

#include "msvc6.h"

namespace game::ai::sectors {
class CAIEcoSectorAIEx {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    static void DeletingDtor(CAIEcoSectorAIEx *self);                    /* 0x507DA0 (slot 0), ret 4 */
    void Execute();                                                      /* 0x507C60 (slot 1), ret 4 */
    /* 0x507BA0 (thiscall, no arguments; ret 0): the body of the destructor. Sets the vtable 0x5F6108; releases the owned object at
     * +0x2C (its vtable slot 0, stdcall with the object) and the one at +0x28 (its vtable slot 1, thiscall with flag 1); then clears
     * the item vector (end = begin, the count +0x14 zero) and frees its block (begin). The original's exception frame is not
     * reproduced: the body only destroys members. */
    void DtorBody();

    uint32_t vptr;          /* +0x00: the vtable 0x5F6108 (the body sets it) */
    int32_t  sector;        /* +0x04: the eco sector id (an index of the table at 0x7798A4, below 0x4000) */
    int32_t  player;        /* +0x08: the player index (the sector's owner is checked against it) */
    uint8_t  pad0C[0x08];   /* +0x0C */
    int32_t  unk14;         /* +0x14: zeroed by the body */
    uint8_t  pad18[0x04];   /* +0x18 */
    void    *listBegin;     /* +0x1C: the items (16 bytes each); the body frees the block */
    void    *listEnd;       /* +0x20 */
    void    *listCap;       /* +0x24 */
    void    *ownedA;        /* +0x28: released by the body (its vtable slot 1 is called thiscall with flag 1) */
    void    *ownedB;        /* +0x2C: run by Execute (its vtable slot 1, stdcall with the object) and released by the body (slot 0, stdcall) */
};
}

static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, vptr) == 0x00, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, sector) == 0x04, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, player) == 0x08, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, unk14) == 0x14, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, listBegin) == 0x1C, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, listCap) == 0x24, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, ownedA) == 0x28, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, ownedB) == 0x2C, "CAIEcoSectorAIEx layout");

/* hook entry points (the rebuilt code of CAIEcoSectorAIEx.cpp; stdcall with the object as the first argument, ret 4) */
void CC_STDCALL S4R_CAIEcoSectorAIEx_DeletingDtor(game::ai::sectors::CAIEcoSectorAIEx *self); /* 0x507DA0 (slot 0) */
void CC_STDCALL S4R_CAIEcoSectorAIEx_Execute(game::ai::sectors::CAIEcoSectorAIEx *self);      /* 0x507C60 (slot 1) */
void CC_THISCALL S4R_CAIEcoSectorAIEx_DtorBody(game::ai::sectors::CAIEcoSectorAIEx *self);    /* 0x507BA0 (thiscall, ret 0) */

#endif
