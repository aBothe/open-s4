/* game/roles/piles/CTradePileRole.cpp - CTradePileRole (CTradePileRole.hpp): 0x41C480 (constructor), 0x41C4A0 (TypeId),
   0x41C8D0 (slot 4), 0x41CC90 (slot 5), 0x41CCD0 (slot 6), 0x41CD10 (slot 7), 0x41CD20 (slot 8), 0x41C630 (slot 9, Attach),
   0x41CB90 (slot 12), 0x41CBE0 (slot 13), 0x41C9B0 (slot 16), 0x41CA00 (slot 17), 0x41C4B0 (slot 19, the scalar deleting
   destructor), 0x41CB60 (State), 0x41CB80 (Counter), 0x41CB70 (SetCounter).
   Not rebuilt yet (original code): the save (slot 1, 0x41C5A0), slots 2 (0x41C780), 3 (0x41C830), 10 (0x41C660), 14 (0x41CC50),
   15 (0x41C950), 18 (0x41CA50) and the load constructor (0x41C4E0).
   The pile helpers 0x41A690, 0x41A6F0 and 0x41A790, the sector lookup 0x4202D0, 0x49AB10 and the object tables are the original's. */
#include "s4.h"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/CPile.hpp"
#include "game/ObjectBase.hpp"

/* the game's values and original functions still called (their stack cleanup as in the disassembly) */
#define TRADE_TYPE_ID        GAME_VAR(int, 0x00627AD8)   /* the role's type id (slot 0) */
#define OBJECT_TABLE         ((void **)0x00738A4C)       /* the object table by id (see CObjectView.cpp) */
#define ECO_SECTOR_TABLE     ((void **)0x007798A4)       /* the eco sectors by id (see CEcoSectorManager.cpp) */
#define PILEROLE_DELETE_FLAG 0x01                        /* bit 0 of the scalar deleting destructor: free the block */

#define ORIG_5AFEF6   ((void (CC_CDECL *)(void *))0x005AFEF6)                                  /* ret 0 */
#define ORIG_41A790(p)        ((void (CC_THISCALL *)(void *))0x0041A790)(p)                    /* ret 0 */
#define ORIG_41A690(p, a, b)  ((void (CC_THISCALL *)(void *, int, int))0x0041A690)(p, a, b)   /* ret 8 */
#define ORIG_41A6F0(p, a, b)  ((void (CC_THISCALL *)(void *, int, int))0x0041A6F0)(p, a, b)   /* ret 8 */
#define ORIG_4202D0(e)        ((uint32_t (CC_THISCALL *)(void *))0x004202D0)(e)                /* ret 0; the entry is in ecx */
#define ORIG_49AB10(s, a, b)  ((void (CC_THISCALL *)(void *, int, unsigned))0x0049AB10)(s, a, b) /* ret 8 */

/* the pile's virtual slot 10 is ObjectBase::GetByte21 (0x472A60, ret 0) */
#define PILE_VT_GETBYTE21(p)  ((unsigned (CC_THISCALL *)(void *))VFUNC(p, 10))(p)

/* the trade states compared by the functions (the value of State()) */
#define TRADE_STATE_1  1
#define TRADE_STATE_2  2
#define TRADE_STATE_0  0

/* the object kind word of a table entry that the slot 4 step looks for */
#define TRADE_ENTRY_KIND_WORD 0x22

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace piles {

/* 0x41C480 (thiscall, no arguments; ret 0): the constructor */
void CTradePileRole::Construct()
{
    savedWord = 0;
    field10 = 0;
    *reinterpret_cast<uintptr_t *>(this) = kVtable;
    state = 0;
    counter = 0;
}

/* 0x41C4A0 (thiscall, no arguments; ret 0) */
int CTradePileRole::TypeId()
{
    return TRADE_TYPE_ID;
}

/* 0x41C8D0 (thiscall, one argument: the pile; ret 4): the base step replacement of the trade role (slot 4) */
void CTradePileRole::Slot4(game::simulation::CPile *pile)
{
    if (Counter() != 0)
        return;
    if (pile->byte47 != 0)
        return;
    if (pile->flag50 != 0) {
        ORIG_41A6F0(pile, 0, 0);
        pile->flag50 = 0;
    }
    state = TRADE_STATE_0;
    int index = pile->word52;               /* zero-extended ushort at +0x52 */
    pile->pileKind = 0;                     /* mov byte [edi+0x44], 0 (the pile's kind byte is cleared here, see CPile.hpp) */
    if (index <= 0)
        return;
    game::simulation::ObjectBase *entry = reinterpret_cast<game::simulation::ObjectBase *>(OBJECT_TABLE[index]);
    if (entry->word0C != TRADE_ENTRY_KIND_WORD)
        return;
    uint32_t sectorIndex = ORIG_4202D0(entry);
    ORIG_49AB10(ECO_SECTOR_TABLE[sectorIndex], index, pile->id);
}

/* 0x41CC90 (thiscall, one argument: the pile; ret 4): slot 5 */
void CTradePileRole::Slot5(game::simulation::CPile *pile)
{
    if (State() != TRADE_STATE_2)
        return;
    if (PILE_VT_GETBYTE21(pile) != pile->byte46)
        return;
    if (pile->flag50 == 0)
        return;
    ORIG_41A6F0(pile, 0, 0);
    pile->flag50 = 0;
}

/* 0x41CCD0 (thiscall, one argument: the pile; ret 4): slot 6 */
void CTradePileRole::Slot6(game::simulation::CPile *pile)
{
    if (State() != TRADE_STATE_2)
        return;
    if (PILE_VT_GETBYTE21(pile) != pile->byte46)
        return;
    if (pile->flag50 != 0)
        return;
    ORIG_41A690(pile, 0, 0);
    pile->flag50 = 1;
}

/* 0x41CD10 (thiscall, one argument, not read; ret 4): slot 7 */
void CTradePileRole::Slot7(void *unused)
{
    (void)unused;
    if (static_cast<int32_t>(counter) > 0)
        counter = counter - 1;
}

/* 0x41CD20 (thiscall, one argument: the pile; ret 4): slot 8 */
void CTradePileRole::Slot8(game::simulation::CPile *pile)
{
    int32_t current = static_cast<int32_t>(counter);
    uint32_t byte47 = pile->byte47;
    uint32_t got = PILE_VT_GETBYTE21(pile);
    int32_t limit = 8 - static_cast<int32_t>(byte47) - static_cast<int32_t>(got);
    if (current < limit)
        counter = static_cast<uint32_t>(current + 1);
}

/* 0x41C630 (thiscall, one argument: the pile; ret 4): slot 9, the attach (the interface attach is not called) */
void CTradePileRole::Attach(game::simulation::CPile *pile)
{
    savedWord = pile->id;
    pile->roleType = 4;
    pile->word2A = 0;
    pile->word28 = 0;
    pile->flag50 = 0;
    state = 0;
}

/* 0x41CB90 (thiscall, two arguments: the pile, the value; ret 8): slot 12 */
void CTradePileRole::Slot12(game::simulation::CPile *pile, int value)
{
    if (State() != TRADE_STATE_1)
        return;
    if (static_cast<int>(PILE_VT_GETBYTE21(pile)) <= static_cast<int>(pile->byte46))
        return;
    if (pile->flag50 != 0)
        return;
    int amount = static_cast<int>(PILE_VT_GETBYTE21(pile)) - static_cast<int>(pile->byte46);
    ORIG_41A690(pile, amount, value);
    pile->flag50 = 1;
}

/* 0x41CBE0 (thiscall, two arguments: the pile, the value; ret 8; returns false): slot 13 */
uint8_t CTradePileRole::Slot13(game::simulation::CPile *pile, int value)
{
    if (State() == TRADE_STATE_1) {
        if (PILE_VT_GETBYTE21(pile) == pile->byte46 && pile->flag50 != 0) {
            ORIG_41A6F0(pile, 0, 0);
            pile->flag50 = 0;
        }
    }
    if (State() == TRADE_STATE_2) {
        int got = static_cast<int>(PILE_VT_GETBYTE21(pile));
        ORIG_41A6F0(pile, got, value);
        pile->flag50 = 0;
    }
    return 0;
}

/* 0x41C9B0 (thiscall, one argument: the pile; ret 4): slot 16 */
void CTradePileRole::Slot16(game::simulation::CPile *pile)
{
    ORIG_41A790(pile);
    if (State() != TRADE_STATE_1)
        return;
    if (static_cast<int>(PILE_VT_GETBYTE21(pile)) <= 0)
        return;
    if (pile->flag50 != 0)
        return;
    ORIG_41A690(pile, static_cast<int>(PILE_VT_GETBYTE21(pile)), 0);
    pile->flag50 = 1;
}

/* 0x41CA00 (thiscall, one argument: the pile; ret 4): slot 17 */
void CTradePileRole::Slot17(game::simulation::CPile *pile)
{
    ORIG_41A790(pile);
    if (State() == TRADE_STATE_1 && pile->flag50 != 0) {
        ORIG_41A6F0(pile, static_cast<int>(PILE_VT_GETBYTE21(pile)), 0);
        pile->flag50 = 0;
    }
    pile->SetTaskByManager(1);
}

/* 0x41C4B0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor (see CAnyWherePileRole.cpp) */
CTradePileRole *CTradePileRole::ScalarDeleting(uint8_t flags)
{
    *reinterpret_cast<uintptr_t *>(this) = IPileRole::kVtable;
    if ((flags & PILEROLE_DELETE_FLAG) != 0)
        ORIG_5AFEF6(this);
    return this;
}

/* 0x41CB60 (thiscall, no arguments; ret 0) */
uint32_t CTradePileRole::State()
{
    return state;
}

/* 0x41CB80 (thiscall, no arguments; ret 0) */
uint32_t CTradePileRole::Counter()
{
    return counter;
}

/* 0x41CB70 (thiscall, one argument: the value; ret 4) */
void CTradePileRole::SetCounter(uint32_t value)
{
    counter = value;
}

}
}
}

CC_THISCALL void S4R_CTradePileRole_Construct(game::roles::piles::CTradePileRole *self)
{
    self->Construct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CTradePileRole_TypeId(game::roles::piles::CTradePileRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_Slot4(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Slot4(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot5(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Slot5(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot6(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Slot6(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot7(game::roles::piles::CTradePileRole *self, void *unused)
{
    self->Slot7(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot8(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Slot8(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Attach(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot12(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, int value)
{
    self->Slot12(pile, value);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CTradePileRole_Slot13(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, int value)
{
    auto result = self->Slot13(pile, value);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_Slot16(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Slot16(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot17(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->Slot17(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CTradePileRole *S4R_CTradePileRole_ScalarDeleting(game::roles::piles::CTradePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CTradePileRole_State(game::roles::piles::CTradePileRole *self)
{
    auto result = self->State();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CTradePileRole_Counter(game::roles::piles::CTradePileRole *self)
{
    auto result = self->Counter();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_SetCounter(game::roles::piles::CTradePileRole *self, uint32_t value)
{
    self->SetCounter(value);
    ROLE_NO_TAIL_JUMP();
}
