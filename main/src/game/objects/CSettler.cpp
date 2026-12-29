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
 *   Write (slot 1, 0x4538D0, a debug dump) is rebuilt, and so is its reverse, the stream constructor ConstructFromStream
 *   (0x4536F0; unwind actions MovingEntity::Destruct and the role's auto_ptr destructor). The role itself is read by
 *   CSettlers::LoadRole (0x4563B0).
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
#include "game/ai/AIMaskTables.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/cheats/CHJBMgr.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/roles/CHJBRole.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/objects/CSettler.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/CGameType.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "util/CTraceRing.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "resources/CGfxManager.hpp"
#include "util/BlockPool.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/EntityAction.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "UnwindGuard.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define CSETTLER_VTBL     ((void *)0x005C8238u)   /* CSettler */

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
    StoreExeVtable(CSETTLER_VTBL);
    return this;
}

/* 0x4536F0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. The unwind actions of the
   original (handler 0x5B371B): state 0 MovingEntity::Destruct (0x479CD0), state 1 the role's auto_ptr destructor (0x4348B0).
   The third state covers the temporary auto_ptr of the loaded role; the member takes its ownership before anything can
   throw, so it has no guard here. */
CSettler *CSettler::ConstructFromStream(msvc6::IStream &stream)
{
    MovingEntity::Read(&stream);
    msvc6::UnwindGuard destructBase([this] { MovingEntity::Destruct(); });

    roleOwned = 0;
    role = nullptr;
    msvc6::UnwindGuard destroyRole([this] {
        if (roleOwned != 0 && role != nullptr)
            role->CallScalarDeleting(1);
    });
    StoreExeVtable(CSETTLER_VTBL);
    task = nullptr;

    uint32_t version = 0;
    stream >> &version;
    if (version != 1u)
        game::persistence::ThrowInvalidEntityVersion();

    int16_t markWord = 0;
    stream >> &markWord;
    uint8_t taskIndex = 0;
    if (markWord != -1) {
        int16_t index = 0;
        stream >> &index;
        taskIndex = static_cast<uint8_t>(index);
    }

    int16_t roleKind = 0;
    stream >> &roleKind;
    game::roles::ISettlerRole *loaded = game::simulation::CSettlers::LoadRole(stream, static_cast<uint8_t>(roleKind));
    roleOwned = loaded != nullptr ? 1 : 0;
    role = loaded;

    game::tasks::EntityTaskList *list = nullptr;
    if (markWord != -1) {
        word48 = static_cast<uint16_t>(markWord);
        list = reinterpret_cast<game::tasks::EntityTaskList *>(
            game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), Race(), static_cast<unsigned>(static_cast<int>(markWord))));
        taskList = list;
    }
    if (list != nullptr) {
        task = list->sentinel->next;
        for (unsigned i = 0; i < taskIndex; ++i)
            task = task->next;
    } else {
        /* no mark word, or no list for it: the list of the settler's type, from its first task */
        word48 = type;
        list = reinterpret_cast<game::tasks::EntityTaskList *>(
            game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), Race(), type));
        taskList = list;
        task = list->sentinel->next;
    }

    role->CallReregisterWalk(this);

    destroyRole.Dismiss();
    destructBase.Dismiss();
    return this;
}

/* calls kept original in this function (their addresses; the names are not known) */
/* the trace line's format, in the game's string table */
static const char *SettlerTraceFormat() { return "CSettler::CSettler(): entity id %u, player %u, settler type %u, position (%i, %i)"; }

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
    StoreExeVtable(CSETTLER_VTBL);

    util::STraceEntry *entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr) {
        entry->format = SettlerTraceFormat();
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

    health = game::roles::SettlerTypeEntry::At(subType + 70u * static_cast<unsigned>(nibble)).maxHealth;

    RemoveFlag(ObjectFlags::Bit11 | ObjectFlags::Selectable);
    AddFlag(ObjectFlags::Visible | ObjectFlags::Working | ObjectFlags::Bit25);
    AddFlag(static_cast<ObjectFlags>(game::simulation::TypeByteTable::Entries()[subType]));

    if (FlagClass() == game::simulation::ObjectClass::Civilian) {
        unsigned cell = CellIndex();
        uint16_t cellWord = ((uint16_t *)game::map::Landscape::Get().TileIds())[cell];
        unsigned sectorId = ::game::map::TileRecord::At(cellWord).EcoSector();
        if (sectorId != 0) {
            game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[sectorId];
            if (sector->owner == player) {
                sector->AddToWord24(static_cast<int>(static_cast<uint16_t>(subType)), 1); /* 0x49A910, ret 8 */
                if ((uint16_t)subType != 1)
                    S4R_CEcoSector_Push(sector, (int)(uint16_t)subType, (unsigned)this->id);
            }
        }
    }

    int width = game::map::Landscape::Get().Size();
    ::game::map::Landscape::Get().CellWords()[width * (int)y + (int)x] = (uint16_t)this->id;
    action = game::EntityAction::None;

    void *newWalker = role->CallMakeWalker(this);
    bool ownsWalker = newWalker != nullptr;

    void *oldWalker = walker;
    if (oldWalker == newWalker) {
        if (ownsWalker)
            walkerOwned = 1;
    } else {
        if (walkerOwned != 0 && oldWalker != nullptr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(oldWalker, 14))(oldWalker, 1);
        walkerOwned = ownsWalker ? 1 : 0;
    }
    walker = (game::movement::CWalking *)newWalker;

    role->CallAssign(this);   /* the settler as the event (BUGS.md row 142) */
    game::roles::GoalTable::SendOwnGoal(this);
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
    StoreExeVtable(CSETTLER_VTBL);
    stepRemaining = 0;
    pos = game::map::MapPosition::Pack(x, y);
    int width = game::map::Landscape::Get().Size();
    ::game::map::Landscape::Get().CellWords()[width * (int)y + (int)x] = (uint16_t)id;

    kind = ObjectKind::Settler;
    this->settlerKind = SettlerKind::Door;
    SetPlayer(typeIndex);
    SetRace(static_cast<game::RaceKind>(::game::CPlayerManager::Info(typeIndex).race));
    this->RemoveFlag(ObjectFlags::Visible | ObjectFlags::Bit11 | ObjectFlags::Selectable | ObjectFlags::Bit17);
    this->AddFlag(ClassValue(game::simulation::ObjectClass::Garrison) | ObjectFlags::Bit16 | ObjectFlags::Bit25);
    action = game::EntityAction::InPlace;

    Reregister();

    /* the role's slot 11 (Assign) with the settler as its event: the original passes esi (bug, BUGS.md row 142) */
    role->CallAssign(this);

    const game::RaceKind goalKind = Race();
    int goal = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), goalKind, 1);
    SetGoal(reinterpret_cast<game::tasks::EntityTaskList *>(goal), 1);
    return this;
}

/* 0x4535E0 (thiscall, no arguments; ret 0): the destructor body (see CSettler.hpp). The role's slot 2 is called with 1 (the
   scalar deleting destructor of the role class frees the role); then MovingEntity::Destruct runs (0x479CD0, with the
   walker and the element array of the base). */
void CSettler::Destruct()
{
    StoreExeVtable(CSETTLER_VTBL);
    if (roleOwned != 0 && role != 0)
        role->CallScalarDeleting(1);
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
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ConstructFromStream(game::simulation::CSettler *self, msvc6::IStream *stream)
{
    game::simulation::CSettler *result = self->ConstructFromStream(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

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
    if (HasFlag(ObjectFlags::OutOfAction))
        return;
    if (HasFlag(ObjectFlags::RoleFirst)) {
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
            roleArg->CallScalarDeleting(1);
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
            role->CallScalarDeleting(1);
        roleOwned = argOwns;
    }
    argOwns = 0;
    role = roleArg;

    /* the new role's slot 11 gets the settler; its slot 5 makes the task (the role is reloaded: slot 11 may change it) */
    role->CallAssign(this);
    void *task = role->CallMakeWalker(this);

    /* auto_ptr{ task != 0, task } into walkerOwned (the owned flag) and walker */
    uint8_t *taskOwns = &walkerOwned;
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
    return Global62A044();
}

int32_t CC_THISCALL S4R_CSettler_ReturnGlobal62A044(game::simulation::CSettler *self)
{
    const int32_t result = self->ReturnGlobal62A044();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x454810 (thiscall, no arguments; ret 0; virtual slot 11): the health cap of the settler's type (see CSettler.hpp) */
uint8_t game::simulation::CSettler::HealthCap()
{
    const game::RaceKind nibble = Race();
    return game::roles::SettlerTypeEntry::At(this->type + 70u * static_cast<unsigned>(nibble)).maxHealth;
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
    return role->CallHandleEvent(this, arg);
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
    const int found = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), goalKind, type);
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
    if (value > 0)
        AddFlag(ObjectFlags::Bit5);
    else
        RemoveFlag(ObjectFlags::Bit5);
    return static_cast<int32_t>(Bits(flags));
}

/* 0x454760 (thiscall, one argument; ret 4; virtual slot 18): the role's slot 21 with the kind */
uint32_t CSettler::KindObjectId(int roleKind)
{
    return role->CallGetByKind(roleKind);
}

/* 0x4539D0 (thiscall, no arguments; ret 0; virtual slot 4). See CSettler.hpp. Order kept: the flag, the walk, the logic
   update, the role's release with -1, the event (random draw first), then the type's release (0x455570). The flags are read
   again after each call, as the original does. */
ObjectFlags CSettler::ReleaseFromWorld()
{
    RemoveFlag(ObjectFlags::AreaWatchOff);
    if (type < CSETTLER_TYPE_BOUND && FlagClass() == game::simulation::ObjectClass::Civilian && HasNoFlag(ObjectFlags::Held))
        AddFlag(ObjectFlags::AreaWatchOff);

    UnregisterUnlessHeld();
    if (IsListed())
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(this));
    game::simulation::CMapObjectMgr::Current()->UnregisterFromLogicUpdate(logicUpdateSlot, id);
    role->ReleaseVirtual(this, -1);

    /* the event path: a type below the bound, a low nibble of zero needs the role's slot 18 to answer 0x12, and bit 8 must be set */
    bool sendEvent = type < CSETTLER_TYPE_BOUND;
    if (sendEvent && FlagClass() == game::simulation::ObjectClass::Civilian)
        sendEvent = role->CallRoleId() == 0x12u;
    if (sendEvent && HasFlag(ObjectFlags::Visible)) {
        const unsigned r = game::CGameType::Current()->random.Next();
        const int count = r < 0x547Au ? 1 : (r < 0xA8F5u ? 2 : 3);
        /* the event manager at 0xA32A28 holds the sender at +0x24 (the effects); its slot 5 is PlaceSettlerEntry */
        void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(CLogic::Current()) + 0x24);
        static_cast<game::CEffects *>(sender)->CallPlaceSettlerEntry(count, 0x29, pos.X(), pos.Y(), static_cast<int>(Player()), 0);
    }

    /* the settler manager (0x72C450) releases the object of the id (CSettlers::ReleaseById, 0x455570) */
    game::simulation::CSettlers::Instance().ReleaseById(static_cast<unsigned>(id));
    RemoveFlag(ObjectFlags::AreaWatchOff);
    return flags;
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

game::simulation::ObjectFlags CC_THISCALL S4R_CSettler_ReleaseFromWorld(game::simulation::CSettler *self)
{
    const game::simulation::ObjectFlags result = self->ReleaseFromWorld();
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
    uint8_t kind18 = static_cast<uint8_t>(role->CallRoleId());
    if (kind18 == 0x17 && ((uint8_t(CC_THISCALL *)(void *))VFUNC(role, 33))(role) != 0)
        kind18 = 0x18;
    stream << ' ' << static_cast<int>(kind18) << ' ';
    ((void(CC_THISCALL *)(void *, msvc6::OStream *))VFUNC(role, 1))(role, &stream);
}

namespace {
/* the team of a player (the dword table at 0x8076DC) */
inline int32_t TeamOf(uint32_t player)
{
    return game::CPlayerManager::Team(static_cast<int>(player));
}

/* the player mask of a player (the dword table at 0x807700) */
inline uint32_t PlayerMaskOf(uint32_t player)
{
    return game::ai::AIMaskTables::PlayerMasks()[player];
}
} /* namespace */

/* 0x4540A0 (thiscall, no arguments; ret 0; virtual slot 5): the settler's draw record. Fills the record at 0x732C98 (its
   image through GfxGetSettlerImage) and the globals the draw code reads, then returns 0x732C98. Returns 0 and writes nothing
   when the flag 0x4000000 is set or the flags 0x80100 are not 0x100. The original has no EH frame here.
   The job (the graphics sequence) is chosen by the flags 0x10000000 and 0x8000000 and by the type (switch table at 0x454460,
   byte index table at 0x454480). The frame is the settler's byte +0x24, changed in the two walk cases of the team branch.
   The globals written: 0x732CAC (health share, flag 0x200), 0x732CAD (the mark of flags 0xF00000), 0x732CAE (the role's
   slot 27 answer with flag 0x200, else '[' with flag 0x400), 0x732CB0 and 0x732CB4 (the role's walk values by flag 0x800),
   0x732F60 (the kind byte +0x0A), 0x732F62 (the gate 0x80100 == 0x100), 0x732F63 (the low byte of the player record dword),
   0x732F64 (the step remaining +0x45), 0x732F65 (the heading, 0xFF with flag 0x800). The walk values are the role's float
   fields +0x24 and +0x28, converted with _ftol (truncation, low dword of the 64-bit result). */
uintptr_t *CSettler::FillDrawRecord()
{
    if (HasFlag(ObjectFlags::OutOfAction))
        return nullptr;
    if (!(HasFlag(ObjectFlags::Visible) && HasNoFlag(ObjectFlags::Hidden)))
        return nullptr;
    if (DrawRecord::PickFlagA() != 0 || DrawRecord::PickFlagB() != 0)
        reinterpret_cast<game::simulation::CBuilding *>(this)->RecordOnScreenValue(); /* 0x470E50: CBuilding::RecordOnScreenValue, called with the settler */

    role->WalkStep(this);

    int32_t race = static_cast<int32_t>(playerAndRace & 0x0Fu);
    const uint32_t owner = playerAndRace >> 4;
    const int32_t local = game::CPlayerManager::LocalPlayer();

    uint32_t job = 0;            /* the graphics job (edi) */
    uint32_t drawFrame = 0;      /* the frame (ebp) */
    uint32_t playerDword = 0;    /* the dword at [esp+0x10]: the player record of the owner or of the cell's player */

    if (HasFlag(ObjectFlags::AreaWatchOff)) {
        if (TeamOf(static_cast<uint32_t>(local)) == TeamOf(owner)) {
            playerDword = game::CPlayerManager::Info(static_cast<int>(owner)).colour;
            job = gfxJob;
            drawFrame = frame;
        } else {
            const uint16_t *tiles = game::map::Landscape::Get().TerritoryIndex();
            const int32_t width = game::map::Landscape::Get().Size();
            const game::map::MapPosition at = pos;
            const int cell = at.Y() * width + static_cast<uint16_t>(at.X());
            const uint32_t tile = tiles[cell];
            const uint32_t cellOwner = game::map::TileRecord::At(tile).OwningPlayer();
            const bool unowned = cellOwner == 0;
            const uint32_t idx = unowned ? static_cast<uint32_t>(local) : cellOwner;
            playerDword = game::CPlayerManager::Info(static_cast<int>(idx)).colour;
            race = game::CPlayerManager::Info(static_cast<int>(idx)).race;
            job = gfxJob;
            drawFrame = frame;

            if (job == 0x12Fu || job == 0x130u) {
                const uint32_t secondJob = unowned ? 0x12Cu : 0x2Cu;
                resources::CGfxManager *gfx = resources::CGfxManager::Current();
                const int32_t n1 = static_cast<int32_t>(S4R_GfxSettlerFrames(gfx, race, job, 2));
                const int32_t n2 = static_cast<int32_t>(S4R_GfxSettlerFrames(gfx, race, secondJob, 2));
                int32_t v = static_cast<int32_t>(drawFrame) - (n1 - n2) / 2;   /* cdq, sub, sar: truncating */
                if (v < 0)
                    v = 0;
                else if (v >= n2)
                    v = n2 - 1;
                drawFrame = static_cast<uint32_t>(v);
                job = secondJob;
            } else if (unowned) {
                job = 0x12Au;
            } else {
                job = static_cast<uint32_t>(role->entity) + 1u;
            }
        }
    } else {
        bool gateOk = false;
        if (HasFlag(ObjectFlags::Bit27)) {
            int32_t first = static_cast<int32_t>(role->CallRoleId());
            gateOk = first == 7;
            if (!gateOk) {
                const int32_t second = static_cast<int32_t>(role->CallRoleId());
                gateOk = second == 0x17;
            }
        }
        bool caseDone = false;
        if (gateOk && (playerAndRace & 0x0Fu) != 3u) {
            if ((PlayerMaskOf(static_cast<uint32_t>(local)) & PlayerMaskOf(owner)) == 0)
                return nullptr;
            /* the switch on the type (word +0x0C) minus 0x1D; the case table is the byte table at 0x454480 */
            static const uint8_t kCaseOfKey[35] = {
                0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 6, 6, 6,
            };
            static const uint32_t kCaseJob[7] = {0xE5, 0xF1, 0x101, 0x10C, 0x115, 0x11E, 0x157};
            const uint32_t key = static_cast<uint32_t>(type) - 0x1Du;
            if (key <= 0x22u) {
                const uint8_t c = kCaseOfKey[key];
                if (c < 7) {
                    job = kCaseJob[c];
                    caseDone = true;
                }
            }
        }
        if (!caseDone)
            job = gfxJob;                         /* 0x4542CE: the default, the word +0x26 */
        playerDword = game::CPlayerManager::Info(static_cast<int>(owner)).colour;
        drawFrame = frame;
    }

    /* 0x4542F3: the object of the settler's id (+0x08) and the flag of the global 0x629BC4 gives the race 5 */
    if (static_cast<uint32_t>(id) == static_cast<uint32_t>(game::cheats::CHJBMgr::ResetFlag()) && game::cheats::CHJBMgr::EnabledCache() > 0)
        race = 5;

    uintptr_t *out = reinterpret_cast<uintptr_t *>(&DrawRecord::Instance());
    S4R_GfxGetSettlerImage(resources::CGfxManager::Current(), out, race, job, drawFrame, static_cast<int8_t>(heading));

    DrawRecord &drawn = DrawRecord::Instance();
    if (HasFlag(ObjectFlags::Bit11)) {
        drawn.direction = 0xFF;
        drawn.flagX = static_cast<int32_t>(static_cast<int64_t>(role->walkX));
        drawn.flagY = static_cast<int32_t>(static_cast<int64_t>(role->walkY));
    } else {
        drawn.direction = static_cast<uint8_t>(heading);
        drawn.flagX = 0;
        drawn.flagY = 0;
    }
    drawn.selectionMark = game::simulation::SelectionMark::None;

    if (HasFlag(ObjectFlags::Selected)) {
        drawn.selectionMark = static_cast<game::simulation::SelectionMark>(((uint8_t (CC_THISCALL *)(void *, CSettler *))VFUNC(role, 27))(role, this));
        const uint32_t cap = HealthCap();
        if (cap != 0) {
            const uint32_t q = (7u * static_cast<uint32_t>(health)) / cap;
            drawn.frame = static_cast<uint8_t>(9u - static_cast<uint8_t>(q));
        }
    } else if (HasFlag(ObjectFlags::SelectedAux)) {
        drawn.selectionMark = game::simulation::SelectionMark::SettlerAuxiliary;
    }

    if (HasFlag(ObjectFlags::SettlerTask | ObjectFlags::Bit21 | ObjectFlags::Bit22 | ObjectFlags::Stunned)) {
        uint8_t mark;
        if (HasFlag(ObjectFlags::SettlerTask))
            mark = 0x20;
        else if (HasFlag(ObjectFlags::Bit21))
            mark = 0x23;
        else
            mark = HasFlag(ObjectFlags::Bit22) ? 0x21 : 0x22;
        drawn.level = mark;
    }

    drawn.stepRemaining = stepRemaining;
    drawn.ownerColour = static_cast<uint8_t>(playerDword);
    drawn.visible = HasFlag(ObjectFlags::Visible) && HasNoFlag(ObjectFlags::Hidden) ? 1 : 0;
    drawn.kind = static_cast<uint8_t>(kind);
    return out;
}

/* the truncation that the original's _ftol does: the low dword of the 64-bit result (used for the role's walk floats) */
static uint32_t FtolLowDword(float value)
{
    return static_cast<uint32_t>(static_cast<int64_t>(value));
}

/* 0x4544B0 (thiscall, one stack argument: the target image record; ret 4; returns eax, see CSettler.hpp). The record's word 2 and 3
   are the role's walk values (+0x24 and +0x28) truncated, the word 3 value is the result. The image call's arguments, in the order
   pushed: the record, the race (low nibble of +0x20), the gfx job word (+0x26), the frame byte (+0x24) and the heading byte (+0x44,
   sign-extended); the global at 0xA32A1C is the object of the call (ecx). */
uint32_t CSettler::StoreTargetImage(game::simulation::DrawRecord::TargetImage *out)
{
    role->WalkStep(this);
    if (!HasFlag(ObjectFlags::Visible))
        return Bits(flags);

    /* 0x585F20: the graphics manager at 0xA32A1C; the target image record is four words (uintptr_t on this target) */
    S4R_GfxGetSettlerImage2(resources::CGfxManager::Current(),
                            reinterpret_cast<uintptr_t *>(out), static_cast<uint32_t>(Race()), gfxJob, frame,
                            static_cast<int32_t>(static_cast<int8_t>(heading)));

    /* the role is read again after the image call, as the original does */
    out->words[2] = FtolLowDword(role->walkX);
    const uint32_t second = FtolLowDword(role->walkY);
    out->words[3] = second;
    return second;
}

} /* namespace game::simulation */

/* the hook entry of CSettler::Write (0x4538D0, thiscall, one argument; ret 4) */
void CC_THISCALL S4R_CSettler_Write(game::simulation::CSettler *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of CSettler::FillDrawRecord (0x4540A0, thiscall, no arguments; ret 0) */
uintptr_t *CC_THISCALL S4R_CSettler_FillDrawRecord(game::simulation::CSettler *self)
{
    uintptr_t *result = self->FillDrawRecord();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of CSettler::StoreTargetImage (0x4544B0, thiscall, one stack argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_CSettler_StoreTargetImage(game::simulation::CSettler *self, game::simulation::DrawRecord::TargetImage *out)
{
    const uint32_t result = self->StoreTargetImage(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::simulation {

/* 0x453C50 (thiscall, ret 0xC). See CSettler.hpp. The original builds the role as an auto_ptr for AssignFleeRole; its
 * temporary holds nothing at any point where it could unwind, so only the delete of the CHJBRole block is guarded. */
void CSettler::ChangeType(unsigned newType, uint8_t sendGoal, uint8_t addToSector)
{
    if (HasFlag(ObjectFlags::OutOfAction))
        return;

    const unsigned cell = CellIndex();
    const uint16_t cellWord = ((uint16_t *)game::map::Landscape::Get().TileIds())[cell];
    const unsigned sectorId = ::game::map::TileRecord::At(cellWord).EcoSector();
    if (sectorId == 0)
        return;
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::Instance().slots[sectorId];
    if (sector->owner != Player())
        return;

    CSettlers &settlers = CSettlers::Instance();
    if (newType == 1) {
        const game::roles::SettlerTypeEntry &entry =
            game::roles::SettlerTypeEntry::At(type + 70u * static_cast<unsigned>(Race()));
        if (entry.sectorGoal != 0)
            CPileManager::Instance()->DepositNear(pos.X(), pos.Y(), entry.sectorGoal, 1);
        if (FlagClass() != game::simulation::ObjectClass::Civilian)
            settlers.UnlinkFromGrid(this);
    }
    settlers.UncountSettler(Player(), type);
    if (FlagClass() == game::simulation::ObjectClass::Civilian)
        sector->AddToWord24(type, -1);
    if (role->CallRoleId() == 0x13u)
        role->ReleaseVirtual(this, -1);

    const unsigned oldType = type;
    reinterpret_cast<game::movement::CWalking *>(this)->UnregisterIfListed();
    type = static_cast<uint16_t>(newType);
    RemoveFlag(ObjectFlags::AreaWatchOff | ObjectFlags::ClassMask);
    AddFlag(static_cast<ObjectFlags>(game::simulation::TypeByteTable::Entries()[newType & 0xFFFFu]) & ~ObjectFlags::AreaWatchOff);
    reinterpret_cast<game::movement::CWalking *>(this)->Reregister();

    void *newRole;
    if (game::cheats::CHJBMgr::ActivePlayer() != 0 && game::cheats::CHJBMgr::ActivePlayer() == static_cast<int>(Player())
        && game::cheats::CHJBMgr::ResetFlag() == 0 && newType == 0x2C) {
        game::cheats::CHJBMgr::ResetFlag() = id;
        CHJBRole *const block = util::NewBytes<CHJBRole>(0x80);
        msvc6::UnwindGuard freeBlock([block] { util::Free(block); });
        newRole = block != nullptr ? ::new (block) CHJBRole(game::roles::ISettlerRole::Created{}) : nullptr;
        freeBlock.Dismiss();
    } else {
        newRole = CSettlers::CreateRole(static_cast<int>(Race()), static_cast<int>(newType));
    }
    AssignFleeRole(newRole != nullptr ? 1 : 0, static_cast<game::roles::ISettlerRole *>(newRole));
    if (sendGoal != 0)
        game::roles::GoalTable::SendOwnGoal(this);

    settlers.CountSettler(static_cast<int>(Player()), type);
    if (FlagClass() != game::simulation::ObjectClass::Civilian) {
        settlers.PlaceSettler(this);
        if (HasFlag(ObjectFlags::SelectedAux)) {
            RemoveFlag(ObjectFlags::SelectedAux);
            AddFlag(ObjectFlags::Selected);
        }
    } else {
        sector->AddToWord24(type, 1);
        if (addToSector != 0)
            S4R_CEcoSector_Push(sector, type, static_cast<unsigned>(id));
    }

    const int packed = static_cast<int>((newType << 16) | oldType);
    const unsigned race = static_cast<unsigned>(Race());
    health = game::roles::SettlerTypeEntry::At(type + 70u * race).maxHealth;
    game::ai::CAIMain::Current()->CallEvent(0x16, static_cast<int>(Player()), id, packed);
}

}

void CC_THISCALL S4R_CSettler_ChangeType(game::simulation::CSettler *self, unsigned newType, unsigned sendGoal, unsigned addToSector)
{
    self->ChangeType(newType, static_cast<uint8_t>(sendGoal), static_cast<uint8_t>(addToSector));
    S4R_NO_TAIL_JUMP();
}
