/**
 * @file CPile.cpp
 * @brief CPile (namespace game::simulation, a subtype of ObjectBase through the IAnimatedEntity part 0x5C2530; vtable 0x5C3A80; kind 0x10)
 * @details
 *   `src/game/objects/CPile.cpp` (with `CPile.hpp`, `EntityConstants.hpp`, `EntityLoad.hpp`)
 *   the creation constructor 0x419AD0 (eleven arguments, ret 0x2C; base construct, the record fields, the sub-object 0x41BBF0, the cell words, the statistics 0x41AAE0, the role's slot 9), the load constructor 0x419D30 (base load, the sub-object load 0x41BC40, the version 1 check, eleven values read as shorts and a bool, the role from the factory 0x41B4D0 by the byte at +0x48), the destructor body 0x419C70 (the owned role's slot 19 with 1, the CEntityEvent records, ObjectBase::Destruct), the scalar deleting destructor 0x419C50 (slot 2) and the pile pool's free 0x41A0F0 (pool 0x68CF60, util::BlockPool), the amount helpers AddAmount 0x41A500 (the house worker's call) and CountAmount 0x41AAE0, with their nested CEcoSector::AddStock 0x49DA10 (CEcoSector.cpp) and CStatistic::Add 0x4B8E30 and Subtract 0x4B8EA0 (CStatistic.cpp). The version error is the invalid-map exception (vtable 0x5C1B88, info 0x60C650) through `EntityLoad.hpp`, shared with CBuilding. Still original: the getter (slot 0, 0x419C40, returns the global 0x627750), the sub-object at +0x5C (0x41BBF0, 0x41BC40, 0x41BCF0; class not known), the role factory 0x41B4D0 (the roles family), the cell helper 0x401C40 and the cell index 0x472930 (map), the zeroing 0x588910 (the pool's debug check), and the other vtable slots (3 to 24). Checked: build, checkrets (1159 hooks, 0 mismatches), Romans 1 seed trace identical with the five hooks left out (7 of 7 lines), a mutant (position + 1 in the constructor) differs in all 7 lines, a temporary hit log in Romans 1 (70 piles constructed, 70 destructor bodies and 70 pool frees at the end of the mission, amounts 0 to 8), a save of Romans 1 (`savetest.ps1 -Name saveP`) loaded back (`loadtest.ps1 -Save saveP`): the load constructor ran 70 times with no exception line; the random map (`random-map.ps1`) starts and renders (the screenshot shows terrain, settlers and buildings). Not checked: whether the owned role's slot 19 ran (no log line in the role path), the version error path (no bad save made), and the pile role's own slots (the roles family).
 */

/*
 * CPile.cpp - CPile (CPile.hpp): the creation constructor 0x419AD0, the load constructor 0x419D30, the destructor body
 * 0x419C70, the scalar deleting destructor 0x419C50 (slot 2) and the pile pool's free 0x41A0F0. The debug dump (slot 1, 0x419EF0)
 * is rebuilt too (Dump), the getter (slot 0, 0x419C40) and the helpers that the bodies call by address (see the macros below) stay original.
 */
#include "game/map/TileRecord.hpp"
#include "game/map/CellRecordMap.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "s4.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/EntityConstants.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "msvc6_stream.h"
#include "util/BlockPool.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/persistence/LoadObjectByKind.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "resources/CGfxManager.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/roles/piles/PileRoleFactory.hpp"

using game::simulation::ObjectFlags;
using game::persistence::ThrowInvalidEntityVersion;
using game::tasks::CEntityEvent;
using game::tasks::ReleaseTaskLists;

namespace game::simulation {

/* the record table of GfxGetObjectImage3 (0xB4 dwords), and the two bytes the record copies to (+0x0A and a flag) */
#define PILE_RECORD_DWORDS    0xB4u

#define CPILE_VTBL            ((void *)0x005C3A80)   /* CPile */
#define PILE_CAPACITY         8                                  /* the most items a pile holds */
/* the cell arrays the constructor marks (the original's 0x681E04 and 0x681CF0 are byte arrays by the cell index; their names
   are not known) and the cells per row (0x6829A8) */

/* The calls to the original helpers, each with its original address and convention. */
/* 0x41BBF0 (thiscall, no arguments; ret 0): the sub-record at +0x5C (0x21 bytes zeroed): CTaskEntryList::Clear, called by the
   CTaskEntryList load. The sub-record's load 0x41BC40 and its add 0x41BAC0 are CTaskEntryList::Load and ::Add (subRecord). */
/* 0x41B4D0 (cdecl, two arguments: the stream, the role type; ret 0): the pile role factory (kept original, the roles family) */
/* 0x401C40 is CPile::SetCellWord (static, see the header): the id of the object in the cell's word */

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
    subRecord.Clear();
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
    this->RemoveFlag(ObjectFlags::OnUpdateList);
    this->AddFlag(ObjectFlags::Visible | ObjectFlags::Working);

    /* the position: x in the low word, y in the high word; the cell index is x + y * width */
    unsigned cellIndex = (unsigned)(game::map::Landscape::Get().Size() * y + x);
    pos = game::map::MapPosition::Pack(x, y);
    unsigned cell = CellIndex();
    SetCellWord(cell, id);
    game::map::Landscape::Get().StepFlags()[cellIndex] = (uint8_t)(game::map::Landscape::Get().StepFlags()[cellIndex] | 7);
    game::map::Landscape::Get().CellFlags()[cellIndex] = (uint8_t)(game::map::Landscape::Get().CellFlags()[cellIndex] | 2);
    CountAmount(amount, 0);
    /* the role's slot 9 with this (no null check, as the original: the creator always passes a role) */
    ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 9))(role, this);
    return this;
}

/* 0x41A500 (thiscall, one argument: the count; ret 4): adds up to count items (see CPile.hpp). The room is the capacity less the
   byte at +0x47 less the amount; the role's slot 2 gets the pile and the count. The original has no NULL check on the role. */
int CPile::AddAmount(int count)
{
    if (count <= 0)
        return 0;
    int room = PILE_CAPACITY - byte47 - amountByte;
    if (room <= 0)
        return 0;
    if (count > room)
        count = room;
    amountByte = (uint8_t)(amountByte + count);
    CountAmount(count, 0);
    ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 2))(role, this, count);
    return count;
}

/* 0x41A560 (thiscall, one argument: the count; ret 4): takes up to count items out of the pile (see CPile.hpp). */
void CPile::TakeAmount(int count)
{
    if (count <= 0)
        return;
    int available = (int)amountByte - (int)byte46;
    if (available <= 0)
        return;
    if (count > available)
        count = available;
    amountByte = (uint8_t)(amountByte - count);
    CountAmount(-count, 0);
    ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 3))(role, this, 1);
    if (amountByte == 0) {
        byte46 = 0;
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 4))(role, this);
    }
}

/* 0x41AAE0 (thiscall, two arguments: the amount, the sector index; ret 8): the statistics of the amount (see CPile.hpp). The original
   takes the sector index as given when it is positive; otherwise the sector is the one of the pile's cell (the record's high word),
   and a cell without a sector ends the call. The sector's stock of the pile kind and the owner's statistics are then updated. */
void CPile::CountAmount(int amount, int sector)
{
    if (amount == 0)
        return;
    if (sector <= 0) {
        unsigned cell = CellIndex();
        unsigned id = game::map::Landscape::Get().TerritoryIndex()[cell];
        sector = ::game::map::TileRecord::At(id).EcoSector();
        if (sector <= 0)
            return;
    }
    game::ecosector::CEcoSector *ecoSector = game::ecosector::CEcoSectorManager::Instance().slots[sector];
    ecoSector->AddStock(pileKind, amount);
    unsigned owner = ecoSector->owner;
    if (amount > 0)
        game::statistics::CStatistic::Instance().Add((int)owner, pileKind, amount);
    else
        game::statistics::CStatistic::Instance().Subtract((int)owner, pileKind, -amount);
}

/* 0x419D30 (thiscall, one argument: the stream; ret 4): the load constructor (see CPile.hpp). The base load and the sub-object
   load come first, then the vtable, the version (1), the eleven values, and the role: the factory of the byte at +0x48; the
   owned flag and the old role are handled as the original does (the same role: the flag is set when it is not NULL; another
   role: the old one is freed through its slot 19 when owned). */
CPile *CPile::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<game::simulation::IAnimatedEntity *>(this)->LoadBase(&stream);
    roleOwned = 0;
    role = 0;
    subRecord.Load(stream);
    vtbl = CPILE_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        ThrowInvalidEntityVersion();
    short value = 0;
    stream >> (&value);
    pileKind = (uint8_t)value;
    stream >> (&value);
    amountByte = (uint8_t)value;
    stream >> (&value);
    byte46 = (uint8_t)value;
    stream >> (&value);
    byte47 = (uint8_t)value;
    stream >> (&value);
    roleType = (uint8_t)value;
    stream >> (&value);
    byte49 = (uint8_t)value;
    stream >> (&value);
    byte4A = (uint8_t)value;
    stream >> (&value);
    word4C = (uint16_t)value;
    stream >> (&value);
    word4E = (uint16_t)value;
    stream >> (&word52);
    bool flag = false;
    stream >> (bool *)(&flag);
    flag50 = flag ? 1 : 0;

    game::roles::IPileRole *newRole = static_cast<game::roles::IPileRole *>(S4R_LoadObjectByKind(&stream, (unsigned)roleType));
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
    reinterpret_cast<util::BlockPool *>(game::simulation::CPileManager::Instance())->FreeBlock(block);
}

/* 0x41A080 (cdecl, one argument: the size; ret 0): the pile pool's alloc. A nonzero size larger than the block size throws
   "Sizes mismatch."; an empty free list is refilled (0x5888A0, BlockPool::Refill, the same pool code); the head block is
   taken; with the debug flag it is marked (0x5888E0, BlockPool::Mark) and the marked pointer is returned. The original's
   unwinding around the throw is not reproduced. */
void *CPile::AllocBlock(int size)
{
    return reinterpret_cast<util::BlockPool *>(game::simulation::CPileManager::Instance())->AllocBlock(size);
}

/* 0x402DB0 (cdecl, one argument; ret 0): the id if the object at the id is a pile, else 0 */
unsigned CPile::IdIfPile(unsigned id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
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
    return self->ConstructForLoad(*(msvc6::IStream *)stream);
}

void CC_THISCALL S4R_CPile_Destruct(game::simulation::CPile *self) { self->Destruct(); }

game::simulation::CPile *CC_THISCALL S4R_CPile_ScalarDeleting(game::simulation::CPile *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

void CC_CDECL S4R_CPile_FreeBlock(void *block) { game::simulation::CPile::FreeBlock(block); }

void *CC_CDECL S4R_CPile_AllocBlock(int size) { return game::simulation::CPile::AllocBlock(size); }

int CC_THISCALL S4R_CPile_AddAmount(game::simulation::CPile *self, int count) { return self->AddAmount(count); }

void CC_THISCALL S4R_CPile_TakeAmount(game::simulation::CPile *self, int count)
{
    self->TakeAmount(count);
}

void CC_THISCALL S4R_CPile_CountAmount(game::simulation::CPile *self, int amount, int sector)
{
    self->CountAmount(amount, sector);
}

/* 0x41A2A0 (thiscall, one argument: the record pointer; ret 4): see CPile.hpp. The record's first two dwords are the output
   of the image lookup 0x5865A0 (CGfxManager). */
void game::simulation::CPile::WriteImageRecord(int32_t *record)
{
    if (pileKind != 0u && pileKind < 0x2Bu && amountByte != 0u) {
        S4R_GfxGetObjectImage3b(resources::CGfxManager::Current(), reinterpret_cast<uintptr_t *>(record), pileKind,
                                amountByte, byte4A); /* 0x5865A0 */
    } else {
        record[0] = 0;
        record[1] = 0;
    }
    record[2] = static_cast<int32_t>(static_cast<int16_t>(word4C));
    record[3] = static_cast<int32_t>(static_cast<int16_t>(word4E));
}

/* 0x41A8C0 (thiscall, one argument: the object id; ret 4): see CPile.hpp. */
void game::simulation::CPile::QueueStep(int objectId)
{
    const int32_t value = subRecord.Remove(static_cast<uint32_t>(objectId));
    if (value < 0) {
        TakeClaimed(-value);
    } else if (value > 0) {
        AddFromReserve(1);
    }
}

/* 0x41A890 (thiscall, one argument: the object id; ret 4; virtual slot 16): see CPile.hpp. The original takes the argument from
   [esp+4], passes the sub-record (this + 0x5C) to 0x41BB10 and branches on the signed result: below 0 gives ReleaseClaimed
   (0x41A620) with the negated value, above 0 gives ReleaseReserve (0x41A670), 0 does nothing. */
void game::simulation::CPile::QueueStepSlot16(int32_t objectId)
{
    const int32_t value = subRecord.Remove(static_cast<uint32_t>(objectId));
    if (value < 0) {
        ReleaseClaimed(static_cast<int32_t>(0u - static_cast<uint32_t>(value)));
    } else if (value > 0) {
        ReleaseReserve();
    }
}

/* 0x41A420 (thiscall, one argument: the count; ret 4): see CPile.hpp. The original's compares are signed (jle/jge); the room is
   8 minus the amount, and the amount is set to 8 when it is above 8 (then the room is none). The byte at +0x47 is the reserved
   room that the count is also cut to. The amount and the reserved byte are written before CountAmount, as in the listing. */
void game::simulation::CPile::AddFromReserve(int count)
{
    int room = 8 - static_cast<int>(amountByte);
    const int reserved = static_cast<int>(byte47);
    if (room < 0) {
        room = 0;
        amountByte = 8;
    }
    int n = count;
    if (n > room)
        n = room;
    if (n > reserved)
        n = reserved;
    if (n > 0) {
        byte47 = static_cast<uint8_t>(byte47 - n);
        amountByte = static_cast<uint8_t>(amountByte + n);
        CountAmount(n, 0);
        ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 2))(role, this, n);
    }
}

/* 0x41A490 (thiscall, one argument: the count; ret 4): see CPile.hpp. Not TakeAmount: the count is cut to the amount byte and
   to the claimed byte (both signed compares), then both bytes drop, and the statistics run with -n before the role's calls. */
void game::simulation::CPile::TakeClaimed(int count)
{
    int n = count;
    const int amount = static_cast<int>(amountByte);
    const int claimed = static_cast<int>(byte46);
    if (n > amount)
        n = amount;
    if (n > claimed)
        n = claimed;
    amountByte = static_cast<uint8_t>(amountByte - n);
    byte46 = static_cast<uint8_t>(byte46 - n);
    CountAmount(-n, 0);
    ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 3))(role, this, 1);
    if (amountByte == 0) {
        byte46 = 0;
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 4))(role, this);
    }
}

/* 0x41A620 (thiscall, one argument: the count; ret 4): see CPile.hpp. The count is cut once to the claimed byte; each step reads
   the byte again, lowers it by one (8 bits) and the role's slot 6 gets this. */
void game::simulation::CPile::ReleaseClaimed(int count)
{
    int n = count;
    const int claimed = static_cast<int>(byte46);
    if (n > claimed)
        n = claimed;
    for (; n > 0; --n) {
        byte46 = static_cast<uint8_t>(byte46 - 1);
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 6))(role, this);
    }
}

/* 0x41A670 (thiscall, no arguments; ret 0): see CPile.hpp. The role is read after the byte is lowered; the slot 8 callee pops
   the pile it gets (its ret 4), so this function needs no ret N. */
void game::simulation::CPile::ReleaseReserve()
{
    byte47 = static_cast<uint8_t>(byte47 - 1);
    ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 8))(role, this);
}

/* 0x41A650 (thiscall, no arguments; ret 0): see CPile.hpp */
void game::simulation::CPile::AddReserve()
{
    byte47 = static_cast<uint8_t>(byte47 + 1);
    ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 7))(role, this);
}

/* 0x41A950 (thiscall, one argument: the object id; ret 4): see CPile.hpp */
void game::simulation::CPile::AddReserveEntry(int objectId)
{
    subRecord.Add(1, id, objectId, 1);
    AddReserve();
}

void CC_THISCALL S4R_CPile_AddReserve(game::simulation::CPile *self)
{
    self->AddReserve();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_AddReserveEntry(game::simulation::CPile *self, int objectId)
{
    self->AddReserveEntry(objectId);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_AddFromReserve(game::simulation::CPile *self, int count)
{
    self->AddFromReserve(count);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_TakeClaimed(game::simulation::CPile *self, int count)
{
    self->TakeClaimed(count);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_ReleaseClaimed(game::simulation::CPile *self, int count)
{
    self->ReleaseClaimed(count);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_ReleaseReserve(game::simulation::CPile *self)
{
    self->ReleaseReserve();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_QueueStepSlot16(game::simulation::CPile *self, int32_t objectId)
{
    self->QueueStepSlot16(objectId);
    S4R_NO_TAIL_JUMP();
}

/* 0x41A2A0 (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_CPile_WriteImageRecord(game::simulation::CPile *self, int32_t *record)
{
    self->WriteImageRecord(record);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x41A8C0 (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_CPile_QueueStep(game::simulation::CPile *self, int objectId)
{
    self->QueueStep(objectId);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

#define PILE_ROLE_SLOT_STEP 10   /* the pile role's slot 10: the role's step of the tick */

/* 0x419D10 */
void CPile::LogicUpdate()
{
    /* the event vector is at +0x34 (its allocator byte is amountLow, which the loop does not touch) */
    if (!ConvertEventIntoGoal())
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, PILE_ROLE_SLOT_STEP))(role, this);
}

}

void CC_THISCALL S4R_CPile_LogicUpdate(game::simulation::CPile *self)
{
    self->LogicUpdate();
}

/* 0x419C40 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x627750 */
int32_t game::simulation::CPile::ReturnGlobal627750()
{
    return Global627750();
}

/* 0x41A5D0 (virtual slot 6; thiscall, one argument; ret 4): returns 0 */
int32_t game::simulation::CPile::ReturnZero(int32_t unused)
{
    (void)unused;
    return 0;
}

int32_t CC_THISCALL S4R_CPile_ReturnZero(game::simulation::CPile *self, int32_t unused)
{
    const int32_t result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41A760 (thiscall, no arguments; plain ret): ((8 - amountByte) * 2 - byte47) * 4000 (the original's lea/shl chain: x5 three
   times is x125, shl 5 is x32). Both bytes are read zero-extended; the result is signed. The name is a guess. */
int32_t game::simulation::CPile::RoomScore()
{
    const int32_t room = (8 - static_cast<int32_t>(amountByte)) * 2 - static_cast<int32_t>(byte47);
    return static_cast<int32_t>(static_cast<uint32_t>(room) * 4000u);
}

int32_t CC_THISCALL S4R_CPile_RoomScore(game::simulation::CPile *self)
{
    const int32_t result = self->RoomScore();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41A5C0 (direct call; thiscall, two arguments that are not read; ret 8): true when the amount byte (+0x45) is above the
 * byte at +0x46 (the available count of TakeAmount), as the original's cmp, sbb, neg sequence computes it */
bool game::simulation::CPile::HasAvailable(int32_t unused1, int32_t unused2)
{
    (void)unused1;
    (void)unused2;
    return amountByte > byte46;
}

int32_t CC_THISCALL S4R_CPile_HasAvailable(game::simulation::CPile *self, int32_t unused1, int32_t unused2)
{
    const int32_t result = self->HasAvailable(unused1, unused2);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CPile_ReturnGlobal627750(game::simulation::CPile *self)
{
    const int32_t result = self->ReturnGlobal627750();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x419C20 (thiscall, no arguments; ret 0): virtual slot 15, returns the pile kind (+0x44) */
uint32_t game::simulation::CPile::GetPileKind()
{
    return pileKind;
}

uint32_t CC_THISCALL S4R_CPile_GetPileKind(game::simulation::CPile *self)
{
    const uint32_t result = self->GetPileKind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x419C30 (thiscall, no arguments; ret 0): virtual slot 10, returns the low byte of the amount (+0x45) */
uint32_t game::simulation::CPile::GetAmountByte()
{
    return amountByte;
}

uint32_t CC_THISCALL S4R_CPile_GetAmountByte(game::simulation::CPile *self)
{
    const uint32_t result = self->GetAmountByte();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41A900 (virtual slot 28; thiscall, one argument; ret 4): the sub-record list visited with the argument */
void game::simulation::CPile::VisitSubRecordSlot20(uint32_t arg)
{
    subRecord.VisitSlot20(arg);
}

void CC_THISCALL S4R_CPile_VisitSubRecordSlot20(game::simulation::CPile *self, uint32_t arg)
{
    self->VisitSubRecordSlot20(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x41A5E0 (virtual slot 8; thiscall, one argument; ret 4): a no-op */
void game::simulation::CPile::NoOpSlot8(int32_t unused)
{
    (void)unused;
}

void CC_THISCALL S4R_CPile_NoOpSlot8(game::simulation::CPile *self, int32_t unused)
{
    self->NoOpSlot8(unused);
    S4R_NO_TAIL_JUMP();
}

uint16_t game::simulation::CPile::ReturnWord52WhenZero(int32_t arg)
{
    if (arg != 0)
        return 0;
    return word52;
}

int32_t CC_THISCALL S4R_CPile_ReturnWord52WhenZero(game::simulation::CPile *self, int32_t arg)
{
    const int32_t result = self->ReturnWord52WhenZero(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41A980 (virtual slot 17; thiscall, two arguments; ret 8): see CPile.hpp. The role's slot 15 is called with (this, old word) */
void game::simulation::CPile::SetWord52OrRelease(int32_t skip, int32_t value)
{
    if (skip != 0)
        return;
    if (value > 0) {
        word52 = static_cast<uint16_t>(value);
        this->AddFlag(ObjectFlags::Bit5);
        return;
    }
    this->RemoveFlag(ObjectFlags::Bit5);
    if (word52 == 0)
        return;
    ReleaseTaskLists(this);
    const int old = word52;
    word52 = 0;
    ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 15))(role, this, old);
}

void CC_THISCALL S4R_CPile_SetWord52OrRelease(game::simulation::CPile *self, int32_t skip, int32_t value)
{
    self->SetWord52OrRelease(skip, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x41A230 (virtual slot 5; thiscall, no arguments; ret 0): see CPile.hpp. The stores to 0x732F60 and 0x732F62 run only on the
   path that calls GfxGetObjectImage3; the other exits skip them. */
game::simulation::DrawRecord *game::simulation::CPile::StepAndDraw()
{
    DrawRecord &record = DrawRecord::Instance();
    for (unsigned i = 0; i < PILE_RECORD_DWORDS; ++i)
        reinterpret_cast<uint32_t *>(&record)[i] = 0;
    if (pileKind == 0 || pileKind >= 0x2B || amountByte == 0)
        return &record;
    S4R_GfxGetObjectImage3(resources::CGfxManager::Current(), reinterpret_cast<uintptr_t *>(&record), pileKind, amountByte, byte4A);
    record.SetKindAndVisibility(static_cast<uint8_t>(kind), flags);
    return &record;
}

/* 0x419EF0 (virtual slot 1; thiscall, one argument: the stream; ret 4): the debug dump, see CPile.hpp. The base is 0x470B10
   (the shared base save, MovingEntity::WriteBase, called by address as CBuilding does), the sub-object is 0x41BCF0 (original,
   ecx = this + 0x5C). The role's slot 1 comes last. */
void game::simulation::CPile::Dump(msvc6::OStream &os)
{
    S4R_MovingEntity_WriteBase(reinterpret_cast<game::simulation::MovingEntity *>(this), &os); /* 0x470B10 */
    subRecord.Save(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << static_cast<int>(pileKind); os << ' ';
    os << ' '; os << static_cast<int>(amountByte); os << ' ';
    os << ' '; os << static_cast<int>(byte46); os << ' ';
    os << ' '; os << static_cast<int>(byte47); os << ' ';
    os << ' '; os << static_cast<int>(roleType); os << ' ';
    os << ' '; os << static_cast<int>(byte49); os << ' ';
    os << ' '; os << static_cast<int>(byte4A); os << ' ';
    os << ' '; os << static_cast<short>(word4C); os << ' ';
    os << ' '; os << static_cast<short>(word4E); os << ' ';
    os << ' '; os << word52; os << ' ';
    os << ' '; os.OutBoolByte(flag50); os << ' ';
    ((void (CC_THISCALL *)(void *, void *))VFUNC(role, 1))(role, &os);
}

/* 0x41A130 (virtual slot 4; thiscall, no arguments; ret 0): ReleaseFromWorld, see CPile.hpp. The original's SEH frame (its
   state is the -1 and 0 stored in the frame; the handler only restores fs:[0], no catch block) is not reproduced. The cell
   index is ObjectBase::CellIndex (0x472930) each time, as in the listing. */
void game::simulation::CPile::ReleaseFromWorld()
{
    unsigned cell = CellIndex();
    SetCellWord(cell, 0);                                                   /* 0x401C40 (cell, 0) */
    cell = CellIndex();
    uint8_t *stepFlags = game::map::Landscape::Get().StepFlags();           /* 0x681E04 */
    stepFlags[cell] = (uint8_t)((stepFlags[cell] & 0xFA) | 2);
    cell = CellIndex();
    uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();           /* 0x681CF0 */
    cellFlags[cell] = (uint8_t)(cellFlags[cell] & 0xFD);

    /* the CEntityEvent of the original's local: vtable 0x5C2524, event 9, type 0, data0 = the id, data1 and data2 zero */
    CEntityEvent event = {(void *)0x005C2524, 9, 0, static_cast<int>(id), 0, 0};
    subRecord.VisitSlot20(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&event)));
    subRecord.VisitSlot17();
    game::simulation::CMapObjectMgr::Current()->UnregisterFromLogicUpdate(managerAnswer, static_cast<int>(id));
    /* 0x41B620: the pile pool's stub (ret 4, nothing to do); it belongs to the pile manager at 0x68CF60 */
    game::simulation::CPileManager::IgnoreId(static_cast<uint32_t>(id));
}

CC_THISCALL void S4R_CPile_ReleaseFromWorld(game::simulation::CPile *self)
{
    self->ReleaseFromWorld();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x41A840 (virtual slot 27; thiscall, one argument: the event; ret 4): see CPile.hpp */
void game::simulation::CPile::HandleRoleEvent(const CEntityEvent *entityEvent)
{
    const int number = entityEvent->event;
    if (number == 7)
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 16))(role, this);
    else if (number == 8)
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 17))(role, this);
    this->AddFlag(ObjectFlags::EventPending);
}

CC_THISCALL game::simulation::DrawRecord *S4R_CPile_StepAndDraw(game::simulation::CPile *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

void CC_THISCALL S4R_CPile_HandleRoleEvent(game::simulation::CPile *self, const game::tasks::CEntityEvent *entityEvent)
{
    self->HandleRoleEvent(entityEvent);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPile_Dump(game::simulation::CPile *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x41A400 (thiscall, one argument: an owner's id; ret 4): the object of that id (CObjectList) gets this pile's id (the word at +8,
   zero-extended) through its virtual slot 29, one argument, which cleans it up (ret 4). The slot's eax is not kept. */
void game::simulation::CPile::GivePileToOwner(uint32_t ownerId)
{
    ObjectBase *owner = CObjectList::Instance()[ownerId];
    ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(owner, 29))(owner, static_cast<uint32_t>(id));
}

/* 0x41A320 (thiscall, one stack argument: the role type; ret 4; returns eax). See CPile.hpp. The role factory 0x41B2D0 is the rebuilt
   CreatePileRole. Both the owned flag and the role pointer are read again after each call, as in the original. */
uint32_t game::simulation::CPile::ReplaceRole(unsigned roleType)
{
    if (word52 != 0) {
        ObjectBase *const owner = CObjectList::Instance()[word52];
        ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(owner, 16))(owner, static_cast<uint32_t>(id));
    }
    game::roles::IPileRole *const newRole = game::roles::piles::CreatePileRole(roleType);
    const bool haveRole = newRole != nullptr;
    if (newRole == role) {
        if (haveRole) {
            roleOwned = 1;
        }
    } else {
        if (roleOwned != 0 && role != nullptr) {
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 19))(role, 1);
        }
        roleOwned = haveRole ? 1 : 0;
    }
    role = newRole;
    return ((uint32_t (CC_THISCALL *)(void *, CPile *))VFUNC(role, 9))(role, this);
}

/* 0x41AA00 (thiscall, no arguments; ret 0). The cell (CellIndex, 0x472930) gives the tile word (TileIds); its TileRecord's eco
   sector index (the high word of the record's dword at +4, i.e. ecoSector) is 0 for none, else slots[index] of the sector
   manager (the table 0x7798A4) gets ProducePile(this) when the amount byte (+0x45) is above the claimed byte (+0x46), both
   unsigned. The original keeps the eax of ProducePile on that path; this is void, and the only caller (the any-where role's
   slot 10, 0x419530) reads no eax. Checked: the listing against the code above, the record offsets (ecoSector at +6). */
void game::simulation::CPile::RequestProduction()
{
    const uint32_t cell = static_cast<uint32_t>(CellIndex());
    const uint16_t word = game::map::Landscape::Get().TileIds()[cell];
    const uint32_t count = game::map::TileRecord::At(word).EcoSector();
    if (count == 0)
        return;
    if (amountByte <= byte46)
        return;
    game::ecosector::CEcoSectorManager::Instance().slots[count]->ProducePile(this);
}

void CC_THISCALL S4R_CPile_RequestProduction(game::simulation::CPile *self)
{
    self->RequestProduction();
    S4R_NO_TAIL_JUMP();
}

/* 0x41A5F0 (thiscall, one stack argument: the count; ret 4): see CPile.hpp. The byte +0x46 is incremented per item (the original's
   inc al, 8 bits), and the role is read again for each item (its slot 5 gets this). */
void game::simulation::CPile::ReserveItems(int count)
{
    for (int i = 0; i < count; ++i) {
        byte46 = static_cast<uint8_t>(byte46 + 1);
        ((void (CC_THISCALL *)(void *, CPile *))VFUNC(role, 5))(role, this);
    }
}

/* 0x41A910 (thiscall, three arguments: the object id, the amount, the flag; ret 0xC): the sub-record gets an entry through
   subRecord.Add (0x41BAC0) with (flag, this pile's id, the object id, the negated amount), then ReserveItems (0x41A5F0) with the amount. */
void game::simulation::CPile::AddEntry(int objectId, int amount, int flag)
{
    subRecord.Add(flag, static_cast<uint32_t>(id), static_cast<uint32_t>(objectId), -amount);
    ReserveItems(amount);
}

/* 0x41ABD0 (thiscall, one stack argument: the sector index; ret 4). The pile leaves the sector: the role's slot 13 gets (this, sector)
   (its answer is dropped), then CountAmount(-amount, sector). The original ends with al = 0 (xor al, al); no caller reads eax (the
   only callers are the ReassignSector of CEcoSectorManager, which drops it), so the function is void. */
void game::simulation::CPile::LeaveSector(int sector)
{
    ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 13))(role, this, sector);
    CountAmount(-static_cast<int>(amountByte), sector);
}

/* 0x41AB70 (thiscall, one stack argument: the sector index; ret 4). The pile joins the sector. The kind is read from the owner of the
   sector: CellRecordMap::Find(GetPileKind(), the owner's dword at 0x7D19B4 + 48 * owner) gives the new kind (the low byte, stored at
   +0x44). Then the role's slot 12 gets (this, sector), and CountAmount(amount, sector) runs. The owner dword is read from a table of
   48-byte records (the first dword of each), and the original calls GetPileKind with that dword still on the stack, which Find then pops. */
void game::simulation::CPile::EnterSector(int sector)
{
    const uint32_t owner = static_cast<uint32_t>(game::ecosector::CEcoSectorManager::SectorSlot(sector)->owner);
    const uint32_t record = static_cast<uint32_t>(game::info::CPlayerInfo::Record(static_cast<int>(owner)).race);
    const uint32_t kind = ((uint32_t (CC_THISCALL *)(void *))VFUNC(this, 15))(this);
    pileKind = static_cast<uint8_t>(game::map::CellRecordMap::Find(kind, record));
    ((void (CC_THISCALL *)(void *, CPile *, int))VFUNC(role, 12))(role, this, sector);
    CountAmount(static_cast<int>(amountByte), sector);
}

/* 0x41AC00 (thiscall, two stack arguments: the sector it leaves and the sector it joins; ret 8). The statistics move: CountAmount(-amount,
   from), then CountAmount(amount, to) with the amount byte (+0x45), then the role's slot 14 gets (this, from, to). */
void game::simulation::CPile::MoveBetweenSectors(int from, int to)
{
    const int amount = static_cast<int>(amountByte);
    CountAmount(-amount, from);
    CountAmount(amount, to);
    ((void (CC_THISCALL *)(void *, CPile *, int, int))VFUNC(role, 14))(role, this, from, to);
}

/* 0x41AA70 (thiscall, one stack argument: the kind; ret 4): see CPile.hpp. The original's order is kept: the kind test (signed), the
   virtual slot 15 compare, ReleaseTaskLists, then the old amount byte is read (after the call), RemoveIfListed (cell 0), the statistics
   with -old, the kind store, the statistics with old, and the cell add when flag50 is set. The flag is read after the statistics.
   Result: al is the bool. Not reproduced: the upper 24 bits of eax, which the original leaves as the callees (CountAmount) left them. */
bool game::simulation::CPile::ChangeKindTo(int kind)
{
    if (kind <= 0 || kind >= 0x2B)
        return false;
    const uint32_t current = ((uint32_t (CC_THISCALL *)(void *))VFUNC(this, 15))(this);
    if (current == static_cast<uint32_t>(kind))
        return false;

    ReleaseTaskLists(this);
    const int oldAmount = static_cast<int>(amountByte);
    game::map::RemoveIfListed(this, 0u);
    CountAmount(-oldAmount, 0);
    pileKind = static_cast<uint8_t>(kind);
    CountAmount(oldAmount, 0);
    if (flag50 != 0)
        game::map::AddToCellList(this, 0xFFFFFFFFu, 0u);
    return true;
}

/* 0x41C050 (static; two stack arguments: the pile and the kind; ret 8; ecx is not read): ChangeKindTo. The original returns the whole
   eax of 0x41AA70; here the bool is returned as 0 or 1 (see ChangeKindTo). */
uint32_t game::simulation::CPile::ChangeKind(CPile *pile, int kind)
{
    return pile->ChangeKindTo(kind) ? 1u : 0u;
}

CC_THISCALL void S4R_CPile_GivePileToOwner(game::simulation::CPile *self, uint32_t ownerId)
{
    self->GivePileToOwner(ownerId);
    S4R_NO_TAIL_JUMP();
}

/* 0x41A320 (thiscall, one stack argument; ret 4; returns eax): the hook entry of ReplaceRole */
CC_THISCALL uint32_t S4R_CPile_ReplaceRole41A320(game::simulation::CPile *self, unsigned roleType)
{
    const uint32_t r = self->ReplaceRole(roleType);
    /* not a tail call: the result is returned after this function's own ret 4 */
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CPile_AddEntry(game::simulation::CPile *self, int objectId, int amount, int flag)
{
    self->AddEntry(objectId, amount, flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CPile_LeaveSector(game::simulation::CPile *self, int sector)
{
    self->LeaveSector(sector);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CPile_EnterSector(game::simulation::CPile *self, int sector)
{
    self->EnterSector(sector);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CPile_MoveBetweenSectors(game::simulation::CPile *self, int from, int to)
{
    self->MoveBetweenSectors(from, to);
    S4R_NO_TAIL_JUMP();
}

/* the static 0x41C050: ecx (the caller's role) is not read */
CC_THISCALL uint32_t S4R_CPile_ChangeKind(void *unusedEcx, game::simulation::CPile *pile, int kind)
{
    uint32_t result = game::simulation::CPile::ChangeKind(pile, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CPile_ChangeKindTo(game::simulation::CPile *self, int kind)
{
    const bool result = self->ChangeKindTo(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CPile_ReserveItems(game::simulation::CPile *self, int count)
{
    self->ReserveItems(count);
    S4R_NO_TAIL_JUMP();
}
