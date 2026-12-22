/**
 * @file CSettler.cpp
 * @brief CSettler (namespace game::simulation, a MovingEntity; vtable 0x5C8238)
 * @details
 *   `CSettler.hpp` holds the class (`+0x60` owned flag, `+0x64` role, `+0x50` auto_ptr task). The load constructor
 *   0x453490, the destructor body 0x4535E0 (no EH frame, as MovingEntity's), the scalar deleting destructor 0x453470
 *   (slot 2) and the settler pool's free 0x4536B0.
 *   AllocBlock (0x453640, cdecl): the settler pool's alloc, util::BlockPool::AllocBlock on the pool of CSettlers (refill
 *   when empty, pop the head, debug mark, the `Sizes mismatch.` throw for a size above the block size, now also
 *   reproduced for the settlers and animals).
 *   AssignFleeRole (0x453AF0, void, two stack arguments: the owned flag and the role as an auto_ptr by value; ret 8).
 *   Its SEH frame (handler 0x5B3740) guards only temporaries whose owned flags are cleared on every path, so no cleanup
 *   is reproduced.
 *   Write (slot 1, 0x4538D0, a debug dump) is rebuilt.
 *   Still original: the creation constructor 0x453180 (trace and SEH frame; calls 0x4533C0, 0x454010, 0x472930, 0x49A910,
 *   0x49A730), and the getter (slot 0, 0x453440, which returns the global
 *   0x62A044, not identified).
 *   Verification: build; checkrets 0 mismatches; Romans 1 seed trace identical with the hooks left out (7 of 7 lines).
 *   The destructors and the pool free ran 161 times in a Romans 1 run, at the end of the mission (teardown), 155 of them
 *   with an owned role. Not exercised: the load constructor (no load in the test), and the destructor during play (no
 *   settler died in the 5 s runs). AssignFleeRole: the romans1 trace does not reach the flee path, so it is verified by
 *   reading only (checkrets 0 mismatches; romans1 identical; random-map runs through).
 */

/*
 * CSettler.cpp - CSettler (CSettler.hpp): the load constructor 0x453490, the destructor body 0x4535E0, the scalar deleting
 * destructor 0x453470 (slot 2) and the settler pool's free 0x4536B0. The debug dump Write (slot 1, 0x4538D0) is at the end.
 * The creation constructor 0x453180 and the getter (slot 0, 0x453440) stay original.
 */
#include "game/map/TileRecord.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/objects/CSettler.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/CGameType.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "util/CTraceRing.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "util/BlockPool.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/EntityAction.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/movement/CWalking.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define CSETTLER_VTBL     ((void *)0x005C8238)   /* CSettler */

/* 0x453490 (thiscall, two arguments: the word, the id; ret 8): the load constructor. MovingEntity::Construct, then the
   settler's own fields, then the vtable. The word goes to +0x0C (ObjectBase::word0C). */
CSettler *CSettler::ConstructForLoad(uint16_t word0C, int id)
{
    MovingEntity::Construct(id);
    roleOwned = 0;
    role = 0;
    stepRemaining = 0;
    kind = ObjectKind::None;
    this->RemoveFlag(ObjectFlags::Visible | ObjectFlags::Bit11 | ObjectFlags::Selectable | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    this->type = word0C;
    action = game::EntityAction::Walk;
    vtbl = CSETTLER_VTBL;
    return this;
}

/* calls kept original in this function (their addresses; the names are not known) */
#define CSETTLER_TRACE_FORMAT     ((const char *)0x0062A060)                                              /* the trace line's format */
#define CSETTLER_SECTOR_SETUP(sector, slot) \
    ((void (CC_THISCALL *)(void *, unsigned, unsigned))0x0049A910)((sector), (slot), 1u)               /* 0x49A910, ret 8 */

/* 0x453180 (thiscall, seven arguments: x, y, the sub-type word, the player, the owned flag, the role, the id; ret 0x1C): the
   creation constructor that places a settler. The original's order is kept: MovingEntity::Construct, the owned flag and the
   role, the vtable, the trace line (five values, the format at 0x62A060, in the sync ring at 0x65D588), the position, the kind
   and the sub-type word, the random draw (draw % 6 goes to +0x44), the player nibble and the table byte (0x7D19B4), the
   health cap (0x72E14A), the flags (0x72E0B4), and, when the flags' low nibble is zero, the eco sector of the cell when its
   owner is the player (0x49A910, then CEcoSector::Push). Then the id cell, the role's MakeWalker (slot 5) with the walker
   slot (flag at +0x50, walker at +0x54), the role's slot 11 with the settler as its event (bug of the original kept, BUGS.md
   row 142), and the goal (SendOwnGoal). The original compares the walker slot with a stack local, which is never equal, so
   its block always runs and the tail that releases the new walker never runs (dropped here). The SEH frame is not
   reproduced, as in ConstructForLoad. The name is a guess. */
CSettler *CSettler::CreateAndPlace(unsigned x, unsigned y, unsigned subType, unsigned player, uint8_t owned, game::roles::ISettlerRole *newRole, int id)
{
    MovingEntity::Construct(id);
    roleOwned = owned;
    role = newRole;
    vtbl = CSETTLER_VTBL;

    util::STraceEntry *entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr) {
        entry->format = CSETTLER_TRACE_FORMAT;
        entry->a = (unsigned)id;
        entry->b = player;
        entry->c = subType;
        entry->d = x;
        entry->e = y;
    }

    stepRemaining = 0;
    pos = game::map::MapPosition::Pack(x, y);
    kind = ObjectKind::Settler;
    this->type = (uint16_t)subType;

    heading = static_cast<game::map::Heading>(game::CGameType::Current()->random.Next() % 6);

    SetPlayer(player);
    SetRace(static_cast<game::RaceKind>(::game::CPlayerManager::Info(player).race));
    const game::RaceKind nibble = Race();

    unsigned healthIndex = 11u * subType + 770u * static_cast<unsigned>(nibble);
    health = *(uint8_t *)(0x0072E14A + healthIndex * 4);

    RemoveFlag(ObjectFlags::Bit11 | ObjectFlags::Selectable);
    AddFlag(ObjectFlags::Visible | ObjectFlags::Bit12 | ObjectFlags::Bit25);
    AddFlag(static_cast<ObjectFlags>(*(uint8_t *)(0x0072E0B4 + subType)));

    if (FlagClass() == 0) {
        unsigned cell = CellIndex();
        uint16_t cellWord = ((uint16_t *)game::map::Landscape::Get().TileIds())[cell];
        unsigned sectorId = ::game::map::TileRecord::At(cellWord).EcoSector();
        if (sectorId != 0) {
            game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[sectorId];
            if (sector->owner == player) {
                CSETTLER_SECTOR_SETUP(sector, (uint16_t)subType);
                if ((uint16_t)subType != 1)
                    S4R_CEcoSector_Push(sector, (int)(uint16_t)subType, (unsigned)this->id);
            }
        }
    }

    int width = game::map::Landscape::Get().Size();
    ::game::map::Landscape::Get().CellWords()[width * (int)y + (int)x] = (uint16_t)this->id;
    action = game::EntityAction::None;

    void *newWalker = ((void *(CC_THISCALL *)(void *, CSettler *))VFUNC(role, 5))(role, this);
    bool ownsWalker = newWalker != nullptr;

    void *oldWalker = walker;
    if (oldWalker == newWalker) {
        if (ownsWalker)
            byte50 = 1;
    } else {
        if (byte50 != 0 && oldWalker != nullptr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(oldWalker, 14))(oldWalker, 1);
        byte50 = ownsWalker ? 1 : 0;
    }
    walker = (game::movement::CWalking *)newWalker;

    ((void (CC_THISCALL *)(void *, CSettler *))VFUNC(role, 11))(role, this);   /* the settler as the event (BUGS.md row 142) */
    S4R_GoalTable_SendOwnGoal(this);
    return this;
}

/* 0x4534D0 (thiscall, six arguments: x, y, the type index, the owned flag, the role, the id; ret 0x18): the creation of a
   settler with its role. The order of the original is kept: MovingEntity::Construct, the owned flag and the role, the
   vtable, the position and the id cell (0x681E08, row width 0x6829A8), the kind and the flags from the type table at
   0x7D19B4 (entries of 0x30 bytes), the registration (ObjectBase::Reregister), the role's slot 11 with the settler itself
   as the event (bug of the original kept, BUGS.md row 142), then the goal of the byte +0x20 (GoalTable::Lookup with word 1)
   given to the goal setter 0x453FB0. The original's SEH frame is not reproduced, as in ConstructForLoad. The type index
   and the goal name are guesses (see the table's and the setter's notes in BUGS.md). */
CSettler *CSettler::Create(unsigned x, unsigned y, unsigned typeIndex, uint8_t owned, game::roles::ISettlerRole *newRole, int id)
{
    MovingEntity::Construct(id);
    roleOwned = owned;
    role = newRole;
    vtbl = CSETTLER_VTBL;
    stepRemaining = 0;
    pos = game::map::MapPosition::Pack(x, y);
    int width = game::map::Landscape::Get().Size();
    ::game::map::Landscape::Get().CellWords()[width * (int)y + (int)x] = (uint16_t)id;

    kind = ObjectKind::Settler;
    this->type = 0x45;
    SetPlayer(typeIndex);
    SetRace(static_cast<game::RaceKind>(::game::CPlayerManager::Info(typeIndex).race));
    this->RemoveFlag(ObjectFlags::Visible | ObjectFlags::Bit11 | ObjectFlags::Selectable | ObjectFlags::Bit17);
    this->AddFlag(ClassValue(0xDu) | ObjectFlags::Bit16 | ObjectFlags::Bit25);
    action = game::EntityAction::InPlace;

    Reregister();

    /* the role's slot 11 (Assign) with the settler as its event: the original passes esi (bug, BUGS.md row 142) */
    ((void (CC_THISCALL *)(void *, CSettler *))VFUNC(role, 11))(role, this);

    const game::RaceKind goalKind = Race();
    int goal = game::roles::GoalTable::Lookup((game::roles::GoalTable *)ROLE_GOAL_OBJECT, goalKind, 1);
    SetGoal(reinterpret_cast<game::tasks::EntityTaskList *>(goal), 1);
    return this;
}

/* 0x4535E0 (thiscall, no arguments; ret 0): the destructor body (see CSettler.hpp). The role's slot 2 is called with 1 (the
   scalar deleting destructor of the role class frees the role); then MovingEntity::Destruct runs (0x479CD0, with the
   walker and the element array of the base). */
void CSettler::Destruct()
{
    vtbl = CSETTLER_VTBL;
    if (roleOwned != 0 && role != 0)
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 2))(role, 1);
    MovingEntity::Destruct();
}

/* 0x453470 (thiscall, one argument: the flags; ret 4): virtual slot 2 of CSettler's vtable. Destruct, and with bit 0 of the
   flags the block goes back to the settler pool. Returns the object (eax). */
CSettler *CSettler::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        FreeBlock(this);
    return this;
}

/* 0x4536B0 (cdecl, one argument: the block; ret 0): the settler pool's free. It is the same pool discipline as the deco
   pool (CDecoObjects, util::BlockPool): the debug check of the block when the pool's debug flag is set, then the block is put at the
   head of the free list (the next pointer is the block's first dword). */
void CSettler::FreeBlock(void *block)
{
    CSettlers::Instance().pool.FreeBlock(block);
}

}

/* the hook entries */
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ConstructForLoad(game::simulation::CSettler *self, unsigned word0C, int id)
{
    return self->ConstructForLoad((uint16_t)word0C, id);
}

game::simulation::CSettler *CC_THISCALL S4R_CSettler_Create(game::simulation::CSettler *self, unsigned x, unsigned y, unsigned typeIndex, unsigned owned, game::roles::ISettlerRole *role, int id)
{
    return self->Create(x, y, typeIndex, (uint8_t)owned, role, id);
}

game::simulation::CSettler *CC_THISCALL S4R_CSettler_CreateAndPlace(game::simulation::CSettler *self, unsigned x, unsigned y, unsigned subType, unsigned player, unsigned owned, game::roles::ISettlerRole *role, int id)
{
    return self->CreateAndPlace(x, y, subType, player, (uint8_t)owned, role, id);
}

void CC_THISCALL S4R_CSettler_Destruct(game::simulation::CSettler *self) { self->Destruct(); }

game::simulation::CSettler *CC_THISCALL S4R_CSettler_ScalarDeleting(game::simulation::CSettler *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

void CC_CDECL S4R_CSettler_FreeBlock(void *block) { game::simulation::CSettler::FreeBlock(block); }

namespace game::simulation {

/* 0x453640 (cdecl, one argument: the size; ret 0; returns the block): the settler pool's alloc, util::BlockPool::AllocBlock on
   CSettlers::Instance().pool (the pool at 0x72C450). */
void *CSettler::AllocBlock(int size)
{
    return CSettlers::Instance().pool.AllocBlock(size);
}

}

void *CC_CDECL S4R_CSettler_AllocBlock(int size) { return game::simulation::CSettler::AllocBlock(size); }

namespace game::simulation {

#define SETTLER_ROLE_SLOT_FIRST  15          /* the role's slot 15: takes the settler; a nonzero answer ends the tick */
#define SETTLER_ROLE_SLOT_STEP   6           /* the role's slot 6: the role's step of the tick */

/* 0x454510 */
void CSettler::LogicUpdate()
{
    const ObjectFlags flags = this->flags;
    if (Any(flags & ObjectFlags::OutOfAction))
        return;
    if (Any(flags & ObjectFlags::RoleFirst)) {
        RemoveFlag(ObjectFlags::RoleFirst);
        if (((uint8_t (CC_THISCALL *)(void *, CSettler *))VFUNC(role, SETTLER_ROLE_SLOT_FIRST))(role, this) != 0)
            return;
    }
    if (ConvertEventIntoGoal())
        return;
    ((void (CC_THISCALL *)(void *, CSettler *))VFUNC(role, SETTLER_ROLE_SLOT_STEP))(role, this);
}

/* 0x454790: the role's slot 17 (the role is the settler's +0x64) gives the damage for the amount; SubHealth takes it */
void CSettler::TakeDamage(int amount)
{
    int damage = ((int(CC_THISCALL *)(void *, int))VFUNC(role, 17))(role, amount);
    SubHealth(damage);
}

}

void CC_THISCALL S4R_CSettler_LogicUpdate(game::simulation::CSettler *self)
{
    self->LogicUpdate();
}

void CC_THISCALL S4R_CSettler_TakeDamage(game::simulation::CSettler *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

/* 0x4547B0 (thiscall, one argument: the amount; ret 4; returns the health): virtual slot 6, the settler's AddHealth. See
   CSettler.hpp. The original's cap is the table value of HealthCap (the same index: 11 * word0C + 770 * low nibble of playerAndRace). */
unsigned CSettler::AddHealthCapped(int amount)
{
    const unsigned cap = HealthCap();
    if (amount >= 0) {
        const int sum = (int)health + amount;
        if (sum <= (int)cap) {
            health = (uint8_t)sum;
            return health;
        }
    }
    health = (uint8_t)cap;
    return 0; /* 0x4547FC: the capped branch returns 0 (xor eax) after storing the cap in health */
}

}

unsigned CC_THISCALL S4R_CSettler_AddHealthCapped(game::simulation::CSettler *self, int amount)
{
    const unsigned result = self->AddHealthCapped(amount);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

/* 0x453AF0 (thiscall, two stack arguments; ret 8; void). See CSettler.hpp. The by-value argument is an auto_ptr:
   its owned flag is cleared once it has been taken (the original's trailing "delete the argument" is therefore dead).
   The original's `this == &rhs` tests are not reproduced: the argument lives on the stack, never in the settler. */
void CSettler::AssignFleeRole(unsigned ownsArg, game::roles::ISettlerRole *roleArg)
{
    /* the early-out: the settler's flag 0x4000000 (word +0x14) makes the change only release the new role */
    if (this->HasFlag(ObjectFlags::OutOfAction))
    {
        if ((ownsArg & 0xFF) && roleArg)
            ((void (CC_THISCALL *)(void *, int))VFUNC(roleArg, 2))(roleArg, 1);
        return;
    }

    ReleaseIdInManager();

    /* role = roleArg (auto_ptr operator=, the owned flag at +0x60, the pointer at +0x64) */
    uint8_t argOwns = static_cast<uint8_t>(ownsArg & 0xFF);
    if (role == roleArg)
    {
        if (argOwns)
            roleOwned = 1;
    }
    else
    {
        if (roleOwned && role)
            ((void (CC_THISCALL *)(void *, int))VFUNC(role, 2))(role, 1);
        roleOwned = argOwns;
    }
    argOwns = 0;
    role = roleArg;

    /* the new role's slot 11 gets the settler; its slot 5 makes the task (the role is reloaded: slot 11 may change it) */
    ((void (CC_THISCALL *)(void *, CSettler *))VFUNC(role, 11))(role, this);
    void *task = ((void *(CC_THISCALL *)(void *, CSettler *))VFUNC(role, 5))(role, this);

    /* auto_ptr{ task != 0, task } into byte50 (the owned flag) and walker */
    uint8_t *taskOwns = &byte50;
    void **taskPtr = reinterpret_cast<void **>(&walker);
    uint8_t tempOwns = task != nullptr ? 1 : 0;
    if (*taskPtr == task)
    {
        if (tempOwns)
            *taskOwns = 1;
    }
    else
    {
        if (*taskOwns && *taskPtr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(*taskPtr, 14))(*taskPtr, 1);
        *taskOwns = tempOwns;
    }
    tempOwns = 0;
    *taskPtr = task;
}

}

void CC_THISCALL S4R_CSettler_AssignFleeRole(game::simulation::CSettler *self, unsigned ownsArg, game::roles::ISettlerRole *roleArg)
{
    self->AssignFleeRole(ownsArg, roleArg);
    S4R_NO_TAIL_JUMP();
}

/* 0x453440 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x62A044 */
int32_t game::simulation::CSettler::ReturnGlobal62A044()
{
    return GAME_VAR(int32_t, 0x0062A044);
}

int32_t CC_THISCALL S4R_CSettler_ReturnGlobal62A044(game::simulation::CSettler *self)
{
    const int32_t result = self->ReturnGlobal62A044();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the health cap table (0x72E14A): 4 bytes per entry, read by HealthCap and CreateAndPlace */
#define CSETTLER_HEALTH_CAP_TABLE  0x0072E14Au

/* 0x454810 (thiscall, no arguments; ret 0; virtual slot 11): the health cap of the settler's type (see CSettler.hpp) */
uint8_t game::simulation::CSettler::HealthCap()
{
    const game::RaceKind nibble = Race();
    const unsigned entry = 11u * this->type + 770u * static_cast<unsigned>(nibble);
    return *reinterpret_cast<const uint8_t *>(CSETTLER_HEALTH_CAP_TABLE + entry * 4u);
}

int32_t CC_THISCALL S4R_CSettler_HealthCap(game::simulation::CSettler *self)
{
    const int32_t result = self->HealthCap();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

/* the settler type bound of 0x4539D0 and 0x453FB0 (`cmp word ptr [esi+0Ch], 43h`): the types below it take the event path */
#define CSETTLER_TYPE_BOUND  0x43u

/* 0x453400 (thiscall, one argument; ret 4; virtual slot 22): the role's slot 24 with the argument (the answer is eax) */
uint32_t CSettler::RoleSlot24(int arg)
{
    return ((uint32_t (CC_THISCALL *)(void *, int))VFUNC(role, 24))(role, arg);
}

/* 0x453410 (thiscall, one argument; ret 4; virtual slot 23): the role's slot 25 with the argument */
uint32_t CSettler::RoleSlot25(int arg)
{
    return ((uint32_t (CC_THISCALL *)(void *, int))VFUNC(role, 25))(role, arg);
}

/* 0x453420 (thiscall, one argument; ret 4; virtual slot 24): the role's slot 26 with the argument */
uint32_t CSettler::RoleSlot26(int arg)
{
    return ((uint32_t (CC_THISCALL *)(void *, int))VFUNC(role, 26))(role, arg);
}

/* 0x453450 (thiscall, one argument; ret 4; virtual slot 27): the role's slot 14 with (the settler, the argument). The original
   pushes the argument first, so the settler is the callee's first parameter. */
uint32_t CSettler::RoleSlot14ForSettler(int arg)
{
    return ((uint32_t (CC_THISCALL *)(void *, CSettler *, int))VFUNC(role, 14))(role, this, arg);
}

/* 0x4533E0 (thiscall, no arguments; ret 0; virtual slot 29): `mov ecx,[ecx+64h]; mov eax,[ecx]; jmp [eax+4Ch]`, the role's
   slot 19 with no argument. The answer is the callee's eax, passed through unchanged: the base 0x444AC0 sets only al, so the
   upper bits stay as the callee left them. The five role classes all have 0x444AC0 here. */
uint32_t CSettler::RoleSlot19()
{
    return ((uint32_t (CC_THISCALL *)(void *))VFUNC(role, 19))(role);
}

/* 0x453430 (thiscall, no arguments; ret 0; virtual slot 30): `jmp [eax+58h]`, the role's slot 22 (0x444AD0 in the base:
   xor eax, eax; ret). The five role classes all have 0x444AD0 here. */
uint32_t CSettler::RoleSlot22()
{
    return ((uint32_t (CC_THISCALL *)(void *))VFUNC(role, 22))(role);
}

/* 0x4533F0 (thiscall, no arguments; ret 0; virtual slot 21): `jmp [eax+5Ch]`, the role's slot 23. The base (0x444AE0) and
   CCarrierRole, CHouseWorkerRole and CHunterRole share it; CPioneerRole has 0x452D90 (xor eax, eax; mov ax, [ecx+2Ch]; ret),
   which is ret 0 too, so the thunk's ret 0 is right for all five. */
uint32_t CSettler::RoleSlot23()
{
    return ((uint32_t (CC_THISCALL *)(void *))VFUNC(role, 23))(role);
}

/* 0x453FB0 (thiscall, two stack arguments: the goal and the word; ret 8; void; virtual slot 28). See CSettler.hpp. The goal is
   the answer of GoalTable::Lookup (a task list, see GoalTable.cpp), the word goes to +0x48. */
void CSettler::SetGoal(game::tasks::EntityTaskList *goal, unsigned word)
{
    if (HasFlag(ObjectFlags::OutOfAction))
        return;
    if (goal != nullptr) {
        word48 = static_cast<uint16_t>(word);
        taskList = goal;
        task = goal->sentinel->next;  /* [goal+4] is the sentinel; its next is the first task */
        role->LogicStep(this);
        return;
    }
    /* no goal given: the table answers for (the kind = low nibble of playerAndRace, the word = the type); a non-zero answer sends the
       settler's own goal (0x454010, GoalTable::SendOwnGoal) */
    const game::RaceKind goalKind = Race();
    const int found = game::roles::GoalTable::Lookup(reinterpret_cast<game::roles::GoalTable *>(ROLE_GOAL_OBJECT), goalKind, type);
    if (found == 0)
        return;
    game::roles::GoalTable::SendOwnGoal(this);
}

/* 0x454720 (thiscall, two stack arguments: the kind and the value; ret 8; virtual slot 17). See CSettler.hpp. */
int32_t CSettler::ReleaseKindFlag(int roleKind, int value)
{
    const uint32_t answer = ((uint32_t (CC_THISCALL *)(void *, int, int))VFUNC(role, 20))(role, roleKind, value);
    if (roleKind != 0)
        return static_cast<int32_t>(answer);
    uint32_t flagBits = Bits(flags);
    if (value > 0)
        flagBits |= Bits(ObjectFlags::Bit5);
    else
        flagBits &= ~Bits(ObjectFlags::Bit5);
    flags = static_cast<ObjectFlags>(flagBits);
    return static_cast<int32_t>(flagBits);
}

/* 0x454760 (thiscall, one argument; ret 4; virtual slot 18): the role's slot 21 with the kind */
uint32_t CSettler::KindObjectId(int roleKind)
{
    return ((uint32_t (CC_THISCALL *)(void *, int))VFUNC(role, 21))(role, roleKind);
}

/* 0x4539D0 (thiscall, no arguments; ret 0; virtual slot 4). See CSettler.hpp. Order kept: the flag, the walk, the logic
   update, the role's release with -1, the event (random draw first), then the type's release (0x455570). The flags are read
   again after each call, as the original does. */
uint32_t CSettler::ReleaseFromWorld()
{
    uint32_t flagBits = Bits(flags) & ~Bits(ObjectFlags::Bit28);
    flags = static_cast<ObjectFlags>(flagBits);
    if (type < CSETTLER_TYPE_BOUND && (flagBits & 0x0Fu) == 0 && (flagBits & 0x8000u) == 0) {
        flagBits |= Bits(ObjectFlags::Bit28);
        flags = static_cast<ObjectFlags>(flagBits);
    }

    UnregisterUnlessHeld();
    if (IsListed())
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(this));
    game::simulation::CMapObjectMgr::Current()->UnregisterFromLogicUpdate(logicUpdateSlot, id);
    role->ReleaseVirtual(this, -1);

    /* the event path: a type below the bound, a low nibble of zero needs the role's slot 18 to answer 0x12, and bit 8 must be set */
    bool sendEvent = type < CSETTLER_TYPE_BOUND;
    if (sendEvent && (Bits(flags) & 0x0Fu) == 0)
        sendEvent = ((uint32_t (CC_THISCALL *)(void *))VFUNC(role, 18))(role) == 0x12u;
    if (sendEvent && (Bits(flags) & 0x100u) != 0) {
        const unsigned r = game::CGameType::Current()->random.Next();
        const int count = r < 0x547Au ? 1 : (r < 0xA8F5u ? 2 : 3);
        /* the event manager at 0xA32A28 holds the sender at +0x24; its slot 5 gets six arguments (the callee is not named yet) */
        void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(CLogic::Current()) + 0x24);
        ((void (CC_THISCALL *)(void *, int, int, int, int, int, int))VFUNC(sender, 5))(
            sender, count, 0x29, pos.X(), pos.Y(), static_cast<int>(Player()), 0);
    }

    /* the settler manager (0x72C450) releases the settler by its id (0x455570, not rebuilt: it reads the object of the id from
       the table at 0x738A4C, then its player and type) */
    ((void (CC_THISCALL *)(void *, unsigned))0x00455570)(&game::simulation::CSettlers::Instance(), static_cast<unsigned>(id));
    flagBits = Bits(flags) & ~Bits(ObjectFlags::Bit28);
    flags = static_cast<ObjectFlags>(flagBits);
    return flagBits;
}

}

uint32_t CC_THISCALL S4R_CSettler_RoleSlot24(game::simulation::CSettler *self, int arg)
{
    const uint32_t result = self->RoleSlot24(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSettler_RoleSlot25(game::simulation::CSettler *self, int arg)
{
    const uint32_t result = self->RoleSlot25(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSettler_RoleSlot26(game::simulation::CSettler *self, int arg)
{
    const uint32_t result = self->RoleSlot26(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSettler_RoleSlot14ForSettler(game::simulation::CSettler *self, int arg)
{
    const uint32_t result = self->RoleSlot14ForSettler(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the tail-jump thunks (0x4533E0 slot 29, 0x453430 slot 30, 0x4533F0 slot 21): ret 0, the answer of the role's callee in eax */
/* the original ends in a tail jump into the role's slot, so the callee's ret decides the stack cleanup; kept as it is */
__attribute__((naked)) uint32_t CC_THISCALL S4R_CSettler_RoleSlot19(game::simulation::CSettler *)
{
    __asm__("movl 0x64(%ecx), %ecx\n\tmovl (%ecx), %eax\n\tjmpl *0x4C(%eax)");
}

/* the original ends in a tail jump into the role's slot, so the callee's ret decides the stack cleanup; kept as it is */
__attribute__((naked)) uint32_t CC_THISCALL S4R_CSettler_RoleSlot22(game::simulation::CSettler *)
{
    __asm__("movl 0x64(%ecx), %ecx\n\tmovl (%ecx), %eax\n\tjmpl *0x58(%eax)");
}

/* the original ends in a tail jump into the role's slot, so the callee's ret decides the stack cleanup; kept as it is */
__attribute__((naked)) uint32_t CC_THISCALL S4R_CSettler_RoleSlot23(game::simulation::CSettler *)
{
    __asm__("movl 0x64(%ecx), %ecx\n\tmovl (%ecx), %eax\n\tjmpl *0x5C(%eax)");
}

void CC_THISCALL S4R_CSettler_SetGoal(game::simulation::CSettler *self, game::tasks::EntityTaskList *goal, unsigned word)
{
    self->SetGoal(goal, word);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CSettler_ReleaseKindFlag(game::simulation::CSettler *self, int roleKind, int value)
{
    const int32_t result = self->ReleaseKindFlag(roleKind, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSettler_KindObjectId(game::simulation::CSettler *self, int roleKind)
{
    const uint32_t result = self->KindObjectId(roleKind);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSettler_ReleaseFromWorld(game::simulation::CSettler *self)
{
    const uint32_t result = self->ReleaseFromWorld();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

/* 0x4538D0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump of a settler. The moving record first
   (MovingEntity::Write, 0x479EC0, called directly as the original does). Then ' ' 1 ' ', then ' ' word48 ' ' (the word +0x48 as a
   short; the original loads it with mov ax). When word48 is not 0xFFFF: ' ' index ' ' with the index of the task +0x5C in the
   list +0x58 (the nodes from the sentinel's first one are counted, as a byte, until the task is met; the list's size when it is
   not met). Then ' ' kind ' ', the role's slot 18 (a byte; 0x17 becomes 0x18 when the role's slot 33 answers nonzero), and
   finally the role's slot 1 with the stream. The eax at the exit is the one that call left (the original's epilogue does not
   set it), so the port returns void like MovingEntity::Write. */
void CSettler::Write(msvc6::OStream &stream)
{
    MovingEntity::Write(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<short>(word48) << ' ';
    if (word48 != 0xFFFFu) {
        const game::tasks::EntityTaskList *list = taskList;
        const game::tasks::EntityTaskNode *const sentinel = list->sentinel;
        uint8_t index = 0;
        const game::tasks::EntityTaskNode *node = sentinel->next;
        while (node != sentinel) {
            if (node == task)
                break;
            node = node->next;
            ++index;
        }
        stream << ' ' << static_cast<int>(index) << ' ';
    }
    uint8_t kind18 = ((uint8_t(CC_THISCALL *)(void *))VFUNC(role, 18))(role);
    if (kind18 == 0x17 && ((uint8_t(CC_THISCALL *)(void *))VFUNC(role, 33))(role) != 0)
        kind18 = 0x18;
    stream << ' ' << static_cast<int>(kind18) << ' ';
    ((void(CC_THISCALL *)(void *, msvc6::OStream *))VFUNC(role, 1))(role, &stream);
}

} /* namespace game::simulation */

/* the hook entry of CSettler::Write (0x4538D0, thiscall, one argument; ret 4) */
void CC_THISCALL S4R_CSettler_Write(game::simulation::CSettler *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}
