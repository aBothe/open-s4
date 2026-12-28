/**
 * @file CCatapult.cpp
 * @brief CCatapult (RTTI, primary vtable 0x5C9D58, derived from CVehicle)
 * @details
 *   Partial: virtual slots 2, 3, 5, 27, 31 (0x463DD0), 33, 34 (0x463DE0), 35, 36, 47, 56 and 57 (0x463800), and the
 *   constructor 0x463700 (rebuilt, not hooked yet). The mixin sub-object at +0xB0 is in CCatapultMixin.cpp. Slot 1 (the debug dump,
 *   0x463940) is rebuilt too.
 */

#include "game/objects/RingScan.hpp"
#include "msvc6.h"
#include "s4.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CCatapult.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/CWheeler.hpp"
#include "msvc6_stream.h"
#include "game/persistence/EntityLoad.hpp"
#include "UnwindGuard.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/CCart.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/ClaimNearestFlaggedInCellPair.hpp"
#include "game/states/CStateGame.hpp"
#include "game/map/Landscape.hpp"
#include "game/tasks/CEntityEvent.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;
using game::tasks::CEntityTask;

namespace game::simulation {

namespace {

/* the neighbour offsets of the ring scan (dx, dy bytes, four bytes per pair) at 0x66E6EC */
inline const int8_t *NeighbourOffsetTable() { return reinterpret_cast<const int8_t *>(EXE_ADDRESS(0x66E6ECu)); }
/* the dword table of the ratio entries (indexed by 7 - q) at 0x62C1F0 */
inline uint32_t &RatioTableEntryAt(uint32_t index) { return *reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x62C1F0u) + 4u * index); }
/* the level table of the Viking and the other races (indexed by 4 - q) at 0x62C1DC */
inline uint32_t &LevelTableFirstEntry() { return *reinterpret_cast<uint32_t *>(EXE_ADDRESS(0x62C1DCu)); }
/* the global pointer at 0x5D78AC to a record (the same global as CVikingWarShip and CWarShip read) */
inline uint8_t *RecordPointerGlobal() { return *reinterpret_cast<uint8_t **>(EXE_ADDRESS(0x5D78ACu)); }
/* the byte global at 0x732BB0 added to the health step (its name is not known) */
inline const uint8_t &HealthStepByte() { return *reinterpret_cast<const uint8_t *>(EXE_ADDRESS(0x732BB0u)); }
/* the dword global at 0x5CB7F8 read by Slot36 (its name is not known) */
/* the dword at 0x5CB7F8 added to the catapult's timer (lastTickD0): the name is a guess from that use */
inline const uint32_t &CatapultTimerInterval() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x005CB7F8u)); }

}

/* 0x463DD0 (thiscall, one argument, not read; ret 4): virtual slot 31 */
void CCatapult::ClearIndex(uint32_t unusedA)
{
    (void)unusedA;
    mixin.targetId = 0;
}

/* 0x463DE0 (thiscall, two arguments, not read; ret 8): virtual slot 34 */
void CCatapult::ClearIndexWithArgs(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
    mixin.targetId = 0;
}

/* 0x463800 (thiscall, no arguments; ret 0; returns 4): virtual slot 57 */
int CCatapult::ConstantFour()
{
    return 4;
}

/* 0x463810 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the deleting destructor. The base body
   0x463830 stores the catapult vtable 0x5C9D58 and the mixin vtable 0x5C9D40 at +0xB0, then jumps to CVehicle::DestroyBase
   (0x469250); here the stores are written out and DestroyBase is called. Bit 0 of the flags frees the object. */
/* 0x463830 (thiscall, no arguments; ret 0): DtorBody, the base body. The vtable 0x5C9D58 at +0, the mixin vtable 0x5C9D40 at +0xB0,
   then DestroyBase (the original's jump to 0x469250). */
void CCatapult::DtorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9D58));
    mixin.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9D40));
    DestroyBase();
}

CCatapult *CCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if ((flags & 1u) != 0) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

/* 0x463700 (thiscall, seven stack arguments; ret 0x1C; returns this): the constructor, see CCatapult.hpp. The original's SEH
   frame is not reproduced (C++ EH is left out): its unwind action for an exception after the base constructor is the
   CVehicle::DestroyBase path (0x5B3DC0 -> 0x45FA80 on this). */
CCatapult *CCatapult::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                                uint32_t finished)
{
    /* base constructor 0x46DEA0 (thiscall, ret 0x1C): the CWheeler constructor, the same seven arguments in the same order (the
       binary treats a catapult as a CWheeler; CWheeler::ConstructCreated is not virtual, so the call is not dispatched) */
    reinterpret_cast<game::simulation::CWheeler *>(this)->ConstructCreated(x, y, player, id, type, heading, finished);

    CCatapultMixin *const mixinPtr = &mixin;   /* lea edi, [esi+0xB0] */

    /* mixin constructor 0x47B320 (CWarriorBehavior::Construct, hooked; thiscall, no arguments; ret 0) */
    reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->Construct();

    mixin.loadFromNeighbourPileEnabled = 1;
    mixin.targetId = 0;
    lastTickD0 = 0;                                                  /* Slot36 compares it with the clock */
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9D58));
    mixinPtr->vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9D40));

    /* mixin init 0x47B350 (CWarriorBehavior::Init, hooked; thiscall, three arguments: the object, -1, 0; ret 0xC) */
    reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->Init(this, -1, 0u);

    /* the low byte of the seventh argument (test bl, bl in the original) */
    if ((finished & 0xFFu) == 0) {
        Slot47();
    }
    return this;
}

}

CC_THISCALL void S4R_CCatapult_ClearIndex(game::simulation::CCatapult *self, uint32_t unusedA)
{
    self->ClearIndex(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

CC_THISCALL void S4R_CCatapult_ClearIndexWithArgs(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB)
{
    self->ClearIndexWithArgs(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

CC_THISCALL int S4R_CCatapult_ConstantFour(game::simulation::CCatapult *self)
{
    return self->ConstantFour();
}

game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_Construct(game::simulation::CCatapult *self, int32_t x, uint32_t y, uint32_t player,
                                                                 uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0x1C of this function */
    return self;
}

/* 0x463B30 (thiscall, no arguments; ret 0): see CCatapult.hpp. */
void game::simulation::CCatapult::LoadFromNeighbourPile()
{
    if (mixin.loadFromNeighbourPileEnabled == 0) {
        return;
    }
    const uint32_t capacity = typeData->ammoCapacity54;
    if (static_cast<uint32_t>(ammoCount) >= capacity) {
        return;
    }
    const uint32_t id = FindOwnedNeighbour();
    if (id == 0) {
        return;
    }
    game::simulation::ObjectBase *pileObj = game::simulation::CObjectList::Instance()[id];
    game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(pileObj);
    const int32_t freeCount = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount);
    const int32_t constant = CallConstantFour();
    int32_t take = constant * freeCount;
    const int32_t room = static_cast<int32_t>(capacity) - static_cast<int32_t>(ammoCount);
    const int32_t divisor = CallConstantFour();
    int32_t count = take / divisor;
    if (take > room) {
        const int32_t divisor2 = CallConstantFour();
        count = room / divisor2;
    }
    pile->TakeAmount(count);
    const int32_t scale = CallConstantFour();
    ammoCount = static_cast<uint8_t>(ammoCount + static_cast<uint8_t>(scale * count));
}

/* 0x4643B0 (thiscall, two arguments, not read; ret 8): virtual slot 35, see CCatapult.hpp. The loop variable of the original
   is the remainder of the byte at +0x44 modulo 6, so the next step counts from the remainder (kept as it is). */
uint32_t game::simulation::CCatapult::FindNeighbourCell(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
    const int32_t start = static_cast<int8_t>(heading);
    const int32_t bound = start + 6;
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int8_t *ring = NeighbourOffsetTable();
    int32_t ringStep = start;
    do {
        ringStep = ringStep % 6;
        const int32_t ringSlot = (ringStep + 3) % 6;
        const int32_t ringIndex = 2 * ringSlot + 8;
        const int32_t dx = ring[ringIndex * 4];
        const int32_t dy = ring[ringIndex * 4 + 1];
        const int32_t nx = x + dx;
        const int32_t ny = y + dy;
        const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        const uint16_t *grid = game::map::Landscape::Get().CellWords();
        const uint16_t cell = grid[static_cast<int32_t>(width) * ny + nx];
        bool found = true;
        if (cell != 0) {
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[cell];
            if (obj->kind == game::simulation::ObjectKind::None) {
                found = false;
            }
        }
        if (found) {
            return (static_cast<uint32_t>(ny) << 16) + static_cast<uint32_t>(nx);
        }
        ringStep = ringStep + 1;
    } while (ringStep < bound);
    return 0;
}

void CC_THISCALL S4R_CCatapult_LoadFromNeighbourPile(game::simulation::CCatapult *self)
{
    self->LoadFromNeighbourPile();
    S4R_NO_TAIL_JUMP();
}

/* 0x463BF0 (thiscall, no arguments; ret 0): see CCatapult.hpp. The original has no null check on the record at +0x60, and
   the same is kept here. The search is FindTargetInRange (0x463C20). */
void game::simulation::CCatapult::AcquireTarget()
{
    if (mixin.targetId != 0) {
        return;
    }
    if (static_cast<uint32_t>(ammoCount) >= typeData->ammoCapacity54) {
        return;
    }
    const uint32_t found = FindTargetInRange();
    mixin.targetId = static_cast<int32_t>(found);
}

CC_THISCALL void S4R_CCatapult_AcquireTarget(game::simulation::CCatapult *self)
{
    self->AcquireTarget();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x463C20 (thiscall, no arguments; ret 0; returns eax, the id of the target or 0): see CCatapult.hpp. The original's SEH frame only
   holds the state of its calls (its unwind actions do not run on the normal path), so it is not reproduced. */
uint32_t game::simulation::CCatapult::FindTargetInRange()
{
    const uint32_t player = Player();
    const uint32_t ownPos = static_cast<uint32_t>(static_cast<int>(this->pos));
    const uint32_t ownX = ownPos & 0xFFFFu;
    const int32_t ownY = static_cast<int32_t>(ownPos) >> 16;
    const int32_t found = static_cast<int32_t>(
        game::ecosector::CEcoSectorManager::Instance().FindNearestPile(player, static_cast<int32_t>(ownX), ownY, typeData->ownerRef50));
    if (found <= 0)
        return 0;

    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(found)];
    int32_t limit = static_cast<int32_t>(typeData->ammoCapacity54) - static_cast<int32_t>(ammoCount);
    const uint32_t objTerm = obj->CallGetHealth();
    const uint32_t classTerm = static_cast<uint32_t>(CallConstantFour());
    if (static_cast<uint32_t>(limit) >= objTerm * classTerm) {
        const uint32_t again = obj->CallGetHealth();
        const uint32_t classAgain = static_cast<uint32_t>(CallConstantFour());
        limit = static_cast<int32_t>(again * classAgain);
    }

    uint32_t out = 0;
    const uint32_t objPos = static_cast<uint32_t>(static_cast<int>(obj->pos));
    game::simulation::ObjectBase *const hit = game::simulation::ClaimNearestFlaggedInCellPair(
        4, player, objPos & 0xFFFFu, static_cast<int32_t>(objPos) >> 16, ownX, static_cast<uint32_t>(ownY), &out);
    const uint32_t scaleOut = static_cast<uint32_t>(CallConstantFour());
    const int32_t scaled = static_cast<int32_t>(scaleOut * out);
    if (scaled < limit)
        limit = scaled;
    if (hit == nullptr || limit <= 0)
        return 0;

    if (hit->type == 1) {
        static_cast<game::simulation::CPile *>(obj)->AddEntry(static_cast<int>(hit->id), 1, 2);
        AppendOwnIdNode(static_cast<uint32_t>(hit->id));
    }
    const int32_t divisor = CallConstantFour();
    const int32_t quotient = limit / divisor;

    game::tasks::CEntityEvent event;
    event.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    event.event = 0xB;
    event.type = 0;
    event.data0 = quotient;
    event.data1 = found;
    event.data2 = static_cast<int>(id);
    hit->CallPostEvent(&event);
    return hit->id;
}

uint32_t CC_THISCALL S4R_CCatapult_FindTargetInRange(game::simulation::CCatapult *self)
{
    const uint32_t result = self->FindTargetInRange();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

CC_THISCALL uint32_t S4R_CCatapult_FindNeighbourCell(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB)
{
    const uint32_t result = self->FindNeighbourCell(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

/* 0x463910 (thiscall, no arguments; ret 0): virtual slot 3, see CCatapult.hpp. The mixin's slot 0 gets the mixin as ecx and three
   stack arguments (this, the dword at +0xBC, the dword at +0xC0); the callee pops them (ret 12). */
void game::simulation::CCatapult::Slot3()
{
    CCatapultMixin *const mixinPtr = &mixin;
    const uint32_t arg2 = mixin.dword0C;
    const uint32_t flags = mixin.walkFlags;
    reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, static_cast<int>(arg2), flags);
    SetTypeRecordAndRegister();
}

void CC_THISCALL S4R_CCatapult_Slot3(game::simulation::CCatapult *self)
{
    self->Slot3();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x463FE0 (thiscall, no arguments; ret 0): virtual slot 47, see CCatapult.hpp. */
void game::simulation::CCatapult::Slot47()
{
    ApplyRecord(nullptr);
    CCatapultMixin *const mixinPtr = &mixin;
    const uint8_t count = taskCursor;
    CEntityTask *entry = nullptr;
    if (count != 0) {
        entry = tasks.first + count - 1;
    }
    if (entry == nullptr) {
        reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, -1, 0u);
    } else {
        const uint8_t kind = entry->type;
        if (kind == 6 || kind == 7 || kind == 8) {
            int16_t *xWord = reinterpret_cast<int16_t *>(&entry->x);
            int16_t *yWord = reinterpret_cast<int16_t *>(&entry->y);
            if (kind == 8 && (*yWord < 0 || *xWord < 0)) {
                const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
                *xWord = static_cast<int16_t>(packed & 0xFFFFu);
                *yWord = static_cast<int16_t>(static_cast<int32_t>(packed) >> 16);
            }
            const uint32_t pos = static_cast<uint32_t>((static_cast<int32_t>(*yWord) << 16) + static_cast<int32_t>(*xWord));
            const uint32_t flag = (kind == 6) ? 0x200000u : 0x100000u;
            reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, static_cast<int>(pos), flag);
        } else {
            reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, -1, 0u);
        }
    }
    CallStepWalk();
}

void CC_THISCALL S4R_CCatapult_Slot47(game::simulation::CCatapult *self)
{
    self->Slot47();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x463AA0 (thiscall, no arguments; ret 0): see CCatapult.hpp. */
uint32_t game::simulation::CCatapult::RatioTableEntry()
{
    const VehicleTypeData *typeRecord = typeData;
    if (typeRecord == nullptr) {
        return 0;
    }
    const uint32_t divisor = typeRecord->hitpoints;
    if (divisor == 0) {
        return 0;
    }
    const uint32_t currentHealth = CallGetHealth();
    const uint32_t healthStep = (7u * currentHealth) / divisor;
    const uint32_t tableIndex = (healthStep <= 7u) ? 7u - healthStep : 0u;
    return RatioTableEntryAt(tableIndex);
}

CC_THISCALL uint32_t S4R_CCatapult_RatioTableEntry(game::simulation::CCatapult *self)
{
    const uint32_t result = self->RatioTableEntry();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* Entry 4 - q of the table at base (q <= 4), else entry 0: the common end of 0x4639F0. */
static uint32_t LevelTablePick(uint32_t base, uint32_t quantizedLevel)
{
    const uint32_t tableIndex = (quantizedLevel <= 4u) ? 4u - quantizedLevel : 0u;
    return *reinterpret_cast<uint32_t *>(base + 4u * tableIndex);
}

/* 0x4639F0 (thiscall, no arguments; ret 0): see CCatapult.hpp. */
uint32_t game::simulation::CCatapult::LevelTableEntry()
{
    const VehicleTypeData *typeRecord = typeData;
    if (typeRecord == nullptr) {
        return 0;
    }
    if (Race() == game::RaceKind::Vikings) {
        uint8_t *kindRecord = RecordPointerGlobal();
        int32_t kindCount = *reinterpret_cast<int32_t *>(kindRecord + 8);
        if (kindCount <= 0) {
            kindCount = 1;
        }
        const uint32_t playerIndex = Player();
        uint32_t mana = static_cast<uint32_t>(S4R_PlayerMana(static_cast<int>(playerIndex)));
        const uint32_t cap = static_cast<uint32_t>(kindCount) * 40u;
        if (cap == 0) {
            return LevelTableFirstEntry();
        }
        if (mana > cap) {
            mana = cap;
        }
        return LevelTablePick(EXE_ADDRESS(0x62C1DCu), (mana * 4u) / cap);
    }
    const uint32_t ammo = ammoCount;
    const uint32_t capacity = typeRecord->ammoCapacity54;
    return LevelTablePick(EXE_ADDRESS(0x62C1DCu), (ammo * 4u) / capacity);
}

CC_THISCALL uint32_t S4R_CCatapult_LevelTableEntry(game::simulation::CCatapult *self)
{
    const uint32_t result = self->LevelTableEntry();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* 0x4642F0 (thiscall, two stack arguments; ret 8; returns al 1 on a hit): see CCatapult.hpp. Identical to the warship's 0x46D570
   except the mixin (+0xB0 here). */
uint8_t game::simulation::CCatapult::ScanRingCells(uint32_t x, int32_t y)
{
    return ScanRingForTarget(this, mixin, x, y);
}

uint8_t CC_THISCALL S4R_CCatapult_ScanRingCells(game::simulation::CCatapult *self, uint32_t x, int32_t y)
{
    const uint8_t result = self->ScanRingCells(x, y);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

/* 0x463B00 (thiscall, no arguments; ret 0): virtual slot 5, see CCatapult.hpp. */
game::simulation::DrawRecord *game::simulation::CCatapult::StepAndDraw()
{
    reinterpret_cast<CWheeler *>(this)->CWheeler::StepAndDraw();
    DrawRecord &record = DrawRecord::Instance();
    if (HasFlag(ObjectFlags::Selected)) {
        record.frame = static_cast<uint8_t>(RatioTableEntry());
        record.level = static_cast<uint8_t>(LevelTableEntry());
    }
    return &record;
}

CC_THISCALL game::simulation::DrawRecord *S4R_CCatapult_StepAndDraw(game::simulation::CCatapult *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x46E780 (thiscall, one argument not read; ret 4): see CCatapult.hpp. */
void game::simulation::CCatapult::AccumulateStep(uint32_t unusedA)
{
    (void)unusedA;
    const uint32_t value = CallGetHealth();
    const VehicleTypeData *typeRecord = typeData;
    if (value < typeRecord->hitpoints) {
        const uint8_t step = HealthStepByte();
        health = static_cast<uint8_t>(health + step);
    }
}

void CC_THISCALL S4R_CCatapult_AccumulateStep(game::simulation::CCatapult *self, uint32_t unusedA)
{
    self->AccumulateStep(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x463F60 (thiscall, no arguments; ret 0): see CCatapult.hpp. The call of 0x47BC10 is made by address: it is a mixin
   function with three stack arguments that it cleans up (ret 0xC). */
void game::simulation::CCatapult::Slot36()
{
    const uint8_t *counter = reinterpret_cast<uint8_t *>(game::states::game::CStateGame::Current());
    const uint32_t base = CatapultTimerInterval();
    const uint32_t currentTick = *reinterpret_cast<const uint32_t *>(counter + 0x20);
    if (lastTickD0 + base < currentTick) {
        LoadFromNeighbourPile();
        const uint32_t id = FindNearbyWord0C17();
        if (id != 0) {
            AccumulateStep(id);
        }
        lastTickD0 = currentTick;
    }
    const bool reached = currentTick >= readyAtTick;
    const uint8_t slotResult = static_cast<uint8_t>(CallHasByte6B());
    uint32_t flags = (slotResult != 0 ? 0u : 2u) | (reached ? 0u : 1u);
    if (this->HasNoFlag(ObjectFlags::Held)) {
        mixin.StepState(this, currentTick, flags);
    }
}

void CC_THISCALL S4R_CCatapult_Slot36(game::simulation::CCatapult *self)
{
    self->Slot36();
    S4R_NO_TAIL_JUMP();
}

/* 0x463DF0 (thiscall, two stack arguments; ret 8): see CCatapult.hpp. */
void game::simulation::CCatapult::Slot33(uint32_t unusedA, uint32_t factor)
{
    (void)unusedA;
    const uint32_t constant = static_cast<uint32_t>(CallConstantFour());
    const uint8_t product = static_cast<uint8_t>(static_cast<uint8_t>(constant) * static_cast<uint8_t>(factor));
    mixin.targetId = 0;
    ammoCount = static_cast<uint8_t>(ammoCount + product);
}

void CC_THISCALL S4R_CCatapult_Slot33(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t factor)
{
    self->Slot33(unusedA, factor);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

/* 0x463E20 (thiscall, one argument: the entity event; ret 4): virtual slot 27, see CCatapult.hpp. The original's SEH frame is not
   reproduced: its only unwind action (try state 0 around the slot-20 call) is 0x41A220, which stores the vtable 0x5C2524 into the
   local event again, so nothing is left to undo. The eax at the return is not reproduced: the member returns nothing. */
void game::simulation::CCatapult::ConvertEventIntoGoal(game::tasks::CEntityEvent *entityEvent)
{
    if (entityEvent != nullptr && entityEvent->event == 0x11 && entityEvent->type == 0xD) {
        const uint32_t packed = static_cast<uint32_t>(entityEvent->data1);
        const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
        const int32_t y = static_cast<int32_t>(packed) >> 16;
        if (ScanRingCells(static_cast<uint32_t>(x), y) != 0) {
            return;
        }
        const int32_t index = mixin.targetId;
        if (index > 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[index];
            if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Settler) {
                if (obj->settlerKind == SettlerKind::Donkey) {
                    void *role = static_cast<game::simulation::CSettler *>(obj)->role;
                    reinterpret_cast<game::roles::settlers::CDonkeyRole *>(role)->SetTargetPos(packed);
                }
                if (obj->settlerKind == SettlerKind::Carrier) {
                    /* the tile record of the cell at this object's position (+0x18 of this): the cell word table 0x681DFC */
                    const uint16_t *cells = game::map::Landscape::Get().TileIds();
                    const int32_t width = game::map::Landscape::Get().Size();
                    const uint32_t here = static_cast<uint32_t>(static_cast<int>(pos));
                    const int32_t hereY = static_cast<int32_t>(here) >> 16;
                    const int32_t hereX = static_cast<int32_t>(here & 0xFFFFu);
                    const uint32_t cell = cells[hereY * width + hereX];
                    const int32_t value = static_cast<int32_t>(game::map::TileRecord::At(cell).EcoSector());
                    game::tasks::CEntityEvent local{};
                    local.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
                    local.event = 9;
                    local.type = 0;
                    local.data0 = static_cast<int32_t>(id);
                    local.data1 = value;
                    local.data2 = 0;
                    obj->CallPostEvent(&local);
                    mixin.targetId = 0;
                }
            }
        }
    }
    S4R_MovingEntity_HandleEvent46E230(this, entityEvent);
}

CC_THISCALL void S4R_CCatapult_ConvertEventIntoGoal(game::simulation::CCatapult *self, game::tasks::CEntityEvent *entityEvent)
{
    self->ConvertEventIntoGoal(entityEvent);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x464460 (thiscall, one argument: the object id; ret 4): virtual slot 56, see CCatapult.hpp. The SEH frame of the original
   (handler 0x5B3E48, try state 0 around the slot-20 call) is not reproduced; its unwind map was not read. */
void game::simulation::CCatapult::Slot56(uint32_t objectId)
{
    reinterpret_cast<game::simulation::CCart *>(this)->HandleObjectReached(objectId);   /* CCart::HandleObjectReached (0x46E100) */
    const int32_t storedObjectId = objectIdA8;
    if (storedObjectId <= 0) {
        return;
    }
    const int32_t index = static_cast<uint32_t>(mixin.targetId);
    if (index <= 0) {
        return;
    }
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[index];
    if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 1) {
        return;
    }
    /* the cell of the position at +0x18 (x low word, y high word) in the cell table 0x681DFC */
    const uint16_t *cells = game::map::Landscape::Get().TileIds();
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t here = static_cast<uint32_t>(static_cast<int>(pos));
    const int32_t hereY = static_cast<int32_t>(here) >> 16;
    const int32_t hereX = static_cast<int32_t>(here & 0xFFFFu);
    const uint32_t cell = cells[hereY * width + hereX];
    const int32_t value = static_cast<int32_t>(game::map::TileRecord::At(cell).EcoSector());
    game::tasks::CEntityEvent local{};
    local.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    local.event = 9;
    local.type = 0;
    local.data0 = static_cast<int32_t>(id);
    local.data1 = value;
    local.data2 = 0;
    obj->CallPostEvent(&local);
    mixin.targetId = 0;
}

CC_THISCALL void S4R_CCatapult_Slot56(game::simulation::CCatapult *self, uint32_t objectId)
{
    self->Slot56(objectId);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x463830 (thiscall, ret 0): thunk to CCatapult::DtorBody */
void CC_THISCALL S4R_CCatapult_DtorBody(game::simulation::CCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::simulation::CCatapult *S4R_CCatapult_DeletingDestructor(game::simulation::CCatapult *self, uint32_t flags)
{
    game::simulation::CCatapult *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x463940 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The wheeler record (CWheeler::Write,
   0x46E030, called on this; the original calls that address), then ' ' 1 ' ', then the mixin's byte at +0xC8 (bool), the target
   index at +0xCC and the dword at +0xD0 (ints), each as ' ' value ' '. */
void game::simulation::CCatapult::Dump(msvc6::OStream &os)
{
    reinterpret_cast<game::simulation::CWheeler *>(this)->Write(os);
    os << ' ' << 1u << ' ' << ' ';
    os.OutBoolByte(mixin.loadFromNeighbourPileEnabled) <<' ' << ' ' << static_cast<int>(mixin.targetId) << ' ' << ' ' << static_cast<int>(lastTickD0) << ' ';
}

CC_THISCALL void S4R_CCatapult_Dump(game::simulation::CCatapult *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x463850 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, see CCatapult.hpp. */
game::simulation::CCatapult *game::simulation::CCatapult::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<game::simulation::CWheeler *>(this)->ConstructForLoad(stream);   /* 0x46DF80 */

    /* the original's EH state is 0 from here on: its unwind action 0x5B3DE0 runs CVehicle::DestroyBase (0x45FA80) on this */
    msvc6::UnwindGuard onThrow([this] { CVehicle::DestroyBase(); });

    CCatapultMixin *const mixinPtr = &mixin;   /* lea ebx, [esi+0xB0] */
    reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->Construct();   /* 0x47B320 */
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9D58));
    mixinPtr->vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9D40));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    bool flag = false;
    stream >> (&flag);
    mixin.loadFromNeighbourPileEnabled = static_cast<uint8_t>(flag);   /* +0xC8 */
    stream >> (reinterpret_cast<int *>(&mixin.targetId));              /* +0xCC */
    stream >> (reinterpret_cast<int *>(&lastTickD0));                  /* +0xD0 */

    onThrow.Dismiss();
    return this;
}

game::simulation::CCatapult *CC_THISCALL S4R_CCatapult_ConstructForLoad(game::simulation::CCatapult *self, msvc6::IStream *stream)
{
    self->ConstructForLoad(*stream);
    S4R_NO_TAIL_JUMP();
    return self;
}
