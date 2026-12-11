/*
 * CPile.cpp - CPile (CPile.hpp): the creation constructor 0x419AD0, the load constructor 0x419D30, the destructor body
 * 0x419C70, the scalar deleting destructor 0x419C50 (slot 2) and the pile pool's free 0x41A0F0. The save (slot 1, 0x419EF0),
 * the getter (slot 0, 0x419C40) and the helpers that the bodies call by address (see the macros below) stay original.
 */
#include "s4.h"
#include "game/CPile.hpp"
#include "game/ObjectIds.hpp"
#include "game/EntityConstants.hpp"
#include "game/EntityLoad.hpp"
#include "game/SaveStream.hpp"
#include "game/animals/AnimalPool.hpp"

namespace game::simulation {

#define CPILE_VTBL            ((void *)0x005C3A80)   /* CPile */
#define PILE_POOL             ((game::animals::AnimalPool *)(uintptr_t)0x0068CF60)   /* the pile block pool (AnimalPool layout) */
/* the cell arrays the constructor marks (the original's 0x681E04 and 0x681CF0 are byte arrays by the cell index; their names
   are not known) and the cells per row (0x6829A8) */
#define CELL_FLAGS_681E04     GAME_VAR(uint8_t *, 0x00681E04)
#define CELL_FLAGS_681CF0     GAME_VAR(uint8_t *, 0x00681CF0)
#define CELL_WIDTH            GAME_VAR(int, 0x006829A8)

/* The calls to the original helpers, each with its original address and convention. */
/* 0x41BBF0 (thiscall, no arguments; ret 0): the sub-object at +0x5C (0x21 bytes zeroed) */
#define CALL_SUBRECORD_CTOR(self)           ((void (CC_THISCALL *)(void *))0x0041BBF0)((self))
/* 0x41BC40 (thiscall, one argument: the stream; ret 4): the sub-object's load (the version 1 record) */
#define CALL_SUBRECORD_LOAD(self, stream)   ((void (CC_THISCALL *)(void *, void *))0x0041BC40)((self), (stream))
/* 0x41B4D0 (cdecl, two arguments: the stream, the role type; ret 0): the pile role factory (kept original, the roles family) */
#define CALL_ROLE_FACTORY(stream, type)     ((game::roles::IPileRole *(CC_CDECL *)(void *, unsigned))0x0041B4D0)((stream), (type))
/* 0x401C40 (cdecl, two arguments: the cell, the id; ret 0): the id of the object in the cell's word (map boundary, kept original) */
#define CALL_SET_CELL_WORD(cell, id)        ((void (CC_CDECL *)(unsigned, int))0x00401C40)((cell), (id))
/* 0x41AAE0 (thiscall, two arguments: the amount, 0; ret 8): the pile's statistics of the amount (kept original) */
#define CALL_PILE_STATISTICS(self, amount)  ((void (CC_THISCALL *)(void *, int, int))0x0041AAE0)((self), (amount), 0)
/* 0x588910 (thiscall, one argument: the address of the block pointer; ret 4): the debug check and unmark of a block being
   freed (not rebuilt; it may change the pointer, so the caller reads it back from its argument slot) */
#define PILE_POOL_UNMARK(pool, local)       (((void (CC_THISCALL *)(void *, void **))0x00588910)((pool), (local)))

/* 0x419AD0 (thiscall, eleven arguments; ret 0x2C): the creation constructor (see CPile.hpp). The original's trace-less order
   is kept: the base, the record fields, the sub-object, the kind and position, the cell words, the statistics and the role's
   slot 9. The vtable of CPile is stored right after the base construct (the original stores the IAnimatedEntity vtable there
   and its own after the sub-object: no call in between reads it). */
CPile *CPile::Construct(int x, int y, uint8_t pileKindArg, int amount, uint8_t roleOwnedArg, game::roles::IPileRole *roleArg,
                        int id, uint8_t byte4AArg, uint8_t byte49Arg, uint16_t word4CArg, uint16_t word4EArg)
{
    ObjectBase::Construct(id);
    vtbl = CPILE_VTBL;
    byte24 = 0;
    byte25 = 0;
    word26 = 0;
    word28 = 0;
    word2A = 0;
    dword2C = 0;
    managerAnswer = -1;
    amountLow = (uint8_t)amount;
    eventsBegin = 0;
    eventsEnd = 0;
    eventsCap = 0;
    pileKind = pileKindArg;
    roleOwned = roleOwnedArg;
    role = roleArg;
    CALL_SUBRECORD_CTOR(subRecord);
    amountByte = (uint8_t)amount;
    byte49 = byte49Arg;
    byte4A = byte4AArg;
    kind = ObjectKind::Pile;
    byte46 = 0;
    byte47 = 0;
    roleType = 0;
    word4C = word4CArg;
    word4E = word4EArg;
    word52 = 0;
    field14 = (field14 & 0xDFFFFFFF) | 0x1100;

    /* the position: x in the low word, y in the high word; the cell index is x + y * width */
    unsigned cellIndex = (unsigned)(CELL_WIDTH * y + x);
    pos = (int)((unsigned)y << 16) + x;
    unsigned cell = CellIndex();
    CALL_SET_CELL_WORD(cell, id);
    CELL_FLAGS_681E04[cellIndex] = (uint8_t)(CELL_FLAGS_681E04[cellIndex] | 7);
    CELL_FLAGS_681CF0[cellIndex] = (uint8_t)(CELL_FLAGS_681CF0[cellIndex] | 2);
    CALL_PILE_STATISTICS(this, amount);
    /* the role's slot 9 with this (no null check, as the original: the creator always passes a role) */
    ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 9))(role, this);
    return this;
}

/* 0x419D30 (thiscall, one argument: the stream; ret 4): the load constructor (see CPile.hpp). The base load and the sub-object
   load come first, then the vtable, the version (1), the eleven values, and the role: the factory of the byte at +0x48; the
   owned flag and the old role are handled as the original does (the same role: the flag is set when it is not NULL; another
   role: the old one is freed through its slot 19 when owned). */
CPile *CPile::ConstructForLoad(void *stream)
{
    CALL_BASE_LOAD(this, stream);
    roleOwned = 0;
    role = 0;
    CALL_SUBRECORD_LOAD(subRecord, stream);
    vtbl = CPILE_VTBL;

    unsigned version = 0;
    LOAD_UINT(stream, &version);
    if (version != 1)
        ThrowInvalidEntityVersion();
    short value = 0;
    LOAD_SHORT(stream, &value);
    pileKind = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    amountByte = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    byte46 = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    byte47 = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    roleType = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    byte49 = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    byte4A = (uint8_t)value;
    LOAD_SHORT(stream, &value);
    word4C = (uint16_t)value;
    LOAD_SHORT(stream, &value);
    word4E = (uint16_t)value;
    LOAD_USHORT(stream, &word52);
    bool flag = false;
    LOAD_BOOL(stream, &flag);
    flag50 = flag ? 1 : 0;

    game::roles::IPileRole *newRole = CALL_ROLE_FACTORY(stream, (unsigned)roleType);
    game::roles::IPileRole *oldRole = role;
    bool haveRole = newRole != 0;
    if (oldRole == newRole) {
        if (haveRole)
            roleOwned = 1;
    } else {
        if (roleOwned != 0 && oldRole != 0)
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(oldRole, 19))(oldRole, 1);
        roleOwned = haveRole ? 1 : 0;
    }
    role = newRole;
    return this;
}

/* 0x419C70 (thiscall, no arguments; ret 0): the destructor body (see CPile.hpp). The vtable becomes CPile's; the owned role gets
   its slot 19 with 1; the vtable becomes the IAnimatedEntity's; the CEntityEvent records get their vtable and the vector is
   freed; then ObjectBase::Destruct. No sub-object destructor runs: the original has none at +0x5C. */
void CPile::Destruct()
{
    vtbl = CPILE_VTBL;
    if (roleOwned != 0 && role != 0)
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 19))(role, 1);

    vtbl = ANIMATED_ENTITY_VTBL;
    uint8_t *record = (uint8_t *)eventsBegin;
    uint8_t *end = (uint8_t *)eventsEnd;
    for (; record != end; record += 0x18)
        *(void **)record = ENTITY_EVENT_VTBL;
    CALL_OPERATOR_DELETE(eventsBegin);
    eventsBegin = 0;
    eventsEnd = 0;
    eventsCap = 0;

    ObjectBase::Destruct();
}

/* 0x419C50 (thiscall, one argument: the flags; ret 4): virtual slot 2 of CPile's vtable, the scalar deleting destructor. Destruct,
   and with bit 0 of the flags the block goes back to the pile pool. Returns the object (eax). */
CPile *CPile::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        FreeBlock(this);
    return this;
}

/* 0x41A0F0 (cdecl, one argument: the block; ret 0): the pile pool's free. The debug check of the block when the pool's debug
   flag is set, then the block is put at the head of the free list (its first dword is the link to the next free block). */
void CPile::FreeBlock(void *block)
{
    void *local = block;
    if (PILE_POOL->debug != 0)
        PILE_POOL_UNMARK(PILE_POOL, &local);
    *(void **)local = PILE_POOL->freeHead;
    PILE_POOL->freeHead = local;
}

/* 0x402DB0 (cdecl, one argument; ret 0): the id if the object at the id is a pile, else 0 */
unsigned CPile::IdIfPile(unsigned id)
{
    ObjectBase *obj = g_objects[id];
    if (obj && obj->kind == ObjectKind::Pile)
        return id;
    return 0;
}

}

/* the hook entries */
unsigned CC_CDECL S4R_CPile_IdIfPile(unsigned id) { return game::simulation::CPile::IdIfPile(id); }

game::simulation::CPile *CC_THISCALL S4R_CPile_Construct(game::simulation::CPile *self, int x, int y, uint8_t pileKind, int amount,
                                                         uint8_t roleOwned, game::roles::IPileRole *role, int id, uint8_t byte4A,
                                                         uint8_t byte49, uint16_t word4C, uint16_t word4E)
{
    return self->Construct(x, y, pileKind, amount, roleOwned, role, id, byte4A, byte49, word4C, word4E);
}

game::simulation::CPile *CC_THISCALL S4R_CPile_ConstructForLoad(game::simulation::CPile *self, void *stream)
{
    return self->ConstructForLoad(stream);
}

void CC_THISCALL S4R_CPile_Destruct(game::simulation::CPile *self) { self->Destruct(); }

game::simulation::CPile *CC_THISCALL S4R_CPile_ScalarDeleting(game::simulation::CPile *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

void CC_CDECL S4R_CPile_FreeBlock(void *block) { game::simulation::CPile::FreeBlock(block); }
