/**
 * @file CPriestRole.cpp
 * @brief CPriestRole (RTTI, vtable 0x5C7E0C, role id 9 = PRIEST), derived from ISelectableSettlerRole (the base was ISettlerRole in the header; the layout is the same, 0x30 bytes)
 * @details
 *   `src/game/roles/settlers/CPriestRole.cpp` (with `CPriestRole.hpp`)
 *   Load (0x451EC0, stream constructor: ISelectableSettlerRole::Load first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list sentinel at +0x34, the count +0x38 = 0, the target +0x3C = -1, the vtable, the version (1, or 2 with the target int; else the settler exception), the count, the entries via `ReadEntityObject` and `EntityTaskList::PushBack`; hooked). Not rebuilt: the EH cleanup frame of 0x451EC0 (0x5B3634). The other functions are rebuilt earlier (see the file header). Checked: build clean, checkrets 2159 hooks, 0 mismatches. No game run for this change; the loader is not run in any test.
 */

/* CPriestRole.cpp - CPriestRole (CPriestRole.hpp): 0x452490 (QueueStep, slot 9), 0x4521E0 (LogicStep, slot 10), 0x452030 (Dump, slot 1),
   0x452510 (HandleEvent, slot 14), 0x4520D0 (Assign, slot 11), 0x451EA0 (ScalarDelete, slot 2), 0x451E80 (RoleId, slot 18),
   0x451E90 (Slot0Value, slot 0), 0x4520C0 (WalkRegister, slot 3), 0x452840 (OwnSelectionMark, slot 27) */
#include "config/MagicConfigTables.hpp"
#include "CFutureEvents.hpp"
#include "s4.h"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/statistics/PlayerCounterRecord.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/SettlerHelpers.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/CEventHelper.hpp"
#include "CInputProcessor.hpp"
#include "game/map/HexDistance.hpp"
#include "game/CGameType.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/map/Landscape.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/roles/settlers/PriestSpellCast.hpp"
#include "game/map/SpiralSearch.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/CEffects.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "msvc6.h"
#include "game/CGroupMgr.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* event types of the priest (the event's +0x04) */
#define PRIEST_EVENT_GOAL_CHECK  3     /* goal of an object: the settler goes to the event's flags, goal 0xC3 */
#define PRIEST_EVENT_SEND        4     /* goal of the settler's own word 0C, the role's state 0x1B */
#define PRIEST_EVENT_CALL        17    /* the call (sub-type 13): the place at the event's entity, goal 0xFC */
#define PRIEST_EVENT_OBJECT      24    /* goal of an object (object id at +0x0C) */
#define PRIEST_EVENT_WALK        25    /* walk to the event's position (x, y at +0x0C), state 0x1B */
#define PRIEST_EVENT_CALL_SUB    13    /* the sub-type of the call event (17) */

/* states of the priest's logic step (the role's byte +4); the numbers are the case labels of the original */
#define PRIEST_STATE_START     7       /* walk to the stored position, then the base step */
#define PRIEST_STATE_WALK      0x0A    /* walk on, the target by the object's distance check */
#define PRIEST_STATE_HALT      0x0E    /* walk to the stored previous position */
#define PRIEST_STATE_CHECK     0x10    /* the target check of the position (the table of the settler kind) */
#define PRIEST_STATE_RANDOM    0x11    /* random walk step (the RNG at 0xA326C0) */
#define PRIEST_STATE_OBJECT    0x18    /* the object of the role (word at +0x20) */

/* the settler flags (ObjectBase::field14) used here */

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */
/* the global int of CPriestRole::Threshold (its name is not known) */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the byte or word at an offset of a settler (the offsets past ObjectBase's size, ObjectBase is 0x24 bytes) */
template <typename T>
T &At(void *p, int offset)
{
    return *reinterpret_cast<T *>(static_cast<char *>(p) + offset);
}

/* the manager's slot 7 with the settler id (0x62C8DC) */
void NotifyManagerSlot7(int id)
{
    ::CGroupMgr *const mgr = ::CGroupMgr::Current();
    mgr->CallProcessTable(static_cast<uint32_t>(id));
}

/* one step of the random generator of CGameType::Current(); returns the whole new seed */
unsigned NextSeed()
{
    return game::CGameType::Current()->random.Step();
}

}

/* the factory case PRIEST of CreateRole: the base constructor and an empty task list; selectedSpell is not set, as in the original */
game::roles::settlers::CPriestRole::CPriestRole(Created)
{
    ISelectableSettlerRole::Construct();
    queue.allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 0x18); /* the original's byte store */
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
}

/* 0x451EA0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor */
CPriestRole *CPriestRole::ScalarDelete(unsigned flags)
{
    this->CPriestRole::~CPriestRole();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x451D90 (thiscall, no arguments; ret 0): the destructor body, see the header. The EH frame of the original is not reproduced: it
   only cleans up while unwinding, and nothing here throws on the normal path. The list is the queue at +0x30 (sentinel at +0x34,
   size at +0x38); its nodes are freed without running their task destructors, as the original does. */
void CPriestRole::DestroyBody()
{

    game::simulation::ObjectBase *settler = game::simulation::CObjectList::Instance()[settlerId];
    if (!settler->HasFlag(game::simulation::ObjectFlags::Held))
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));

    if (targetId != 0) {
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        if (target != nullptr
            && (target->kind == game::simulation::ObjectKind::Vehicle || target->kind == game::simulation::ObjectKind::VehicleAlt)) {
            /* the target's virtual slot 31 (0x7C) with the settler's id, thiscall; the callee cleans its argument */
            static_cast<game::simulation::CVehicle *>(target)->CallNoOpSlot31(settler->id);
        }
    }

    /* the queue: each node is unlinked and freed (operator delete 0x5AFEF6), the size drops by one; then the sentinel is freed */
    game::tasks::EntityTaskNode *const sentinel = queue.sentinel;
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *cur = node;
        node = node->next;
        cur->prev->next = cur->next;
        cur->next->prev = cur->prev;
        CALL_OPERATOR_DELETE(cur);
        queue.size -= 1;
    }
    CALL_OPERATOR_DELETE(sentinel);
    queue.sentinel = nullptr;
    queue.size = 0;

    /* the base destructor body of ISelectableSettlerRole (0x452CB0), which stores the base vtable */
}

/* 0x4B7230 (cdecl, two arguments: the race and the spell; ret 0): the entry of the table at 0x5D7928 clamped to 1..600,
   times 14. */
int32_t CPriestRole::SpellDuration(int32_t race, int32_t spell)
{
    int32_t duration = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellDurations)[race][spell + 2];
    if (duration < 1)
        duration = 1;
    else if (duration > 600)
        duration = 600;
    return duration * 14;
}

/* 0x4B71A0 (cdecl, two arguments: the race and the spell; ret 0): the entries of the tables at 0x5D7900 (lowest) and 0x5D7914
   (highest), each clamped to 1..1000. When the lowest is not below the highest it is the answer; else a draw of the running
   game's generator picks a value from lowest to highest. */
int32_t CPriestRole::SpellAmount(int32_t race, int32_t spell)
{
    int32_t low = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellLimitsMinimum)[race][spell + 2];
    if (low < 1)
        low = 1;
    else if (low > 1000)
        low = 1000;
    int32_t high = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellLimitsMaximum)[race][spell + 2];
    if (high < 1)
        high = 1;
    else if (high > 1000)
        high = 1000;
    if (low >= high)
        return low;
    const uint32_t draw = game::CGameType::Running().random.Step();
    return static_cast<int32_t>((draw >> 16) % static_cast<uint32_t>(high - low + 1)) + low;
}

/* 0x4B6E50 (cdecl, six arguments; ret 0; returns -1, 0 or 1): see the header. Steps, as the original:
   1. player 1 .. count (0x7D207C), spell 0..7, else 0. The race comes from the player table, or from bits 24..26 of the flags
      with flag 0x8000000 (then the flags become (flags & 0xEFFFFFFD) | 5 and the id 0). A race of 5 or more: 0.
   2. The player's record at 0x7D1B68 + 0x90 * player holds the mana (+4, an EncodedMana) and the spell costs (+0x10, xor a
      key of the spell). Flag 1: free; flag 2: half. Too little mana: -1.
   3. The place must be on the map. Without flag 4 and with a caster id, it must be within Threshold of the caster.
   4. With flag 0x10000000 the cast is only sent (slot 3 of the object at CLogic +0x20); else the spell function of the table
      at 0x5D79C8 runs and a zero answer ends with 0.
   5. A paid cast sets bit 0 of the record, takes the mana and raises the cost. The counter at +0x30 + 4 * spell goes up, the
      AI (slot 11) and the script manager (event 0x16) are told; returns 1. */
int32_t CPriestRole::CastSpell(int32_t player, int32_t spell, int32_t x, int32_t y, uint32_t flags, int32_t id)
{
    if (static_cast<uint32_t>(player - 1) >= static_cast<uint32_t>(game::CPlayerManager::NumPlayers()))
        return 0;
    if (static_cast<uint32_t>(spell) >= 8)
        return 0;
    int32_t race = game::CPlayerManager::Info(player).race;
    if ((flags & 0x8000000u) != 0) {
        race = static_cast<int32_t>(flags >> 24) & 7;
        flags = (flags & 0xEFFFFFFDu) | 5u;
        id = 0;
    }
    if (static_cast<uint32_t>(race) >= 5)
        return 0;

    const uint32_t key = static_cast<uint32_t>(-1 - spell) * 0x6CB89CBBu;
    game::statistics::PlayerCounterRecord &record = game::statistics::PlayerCounterRecord::Of(static_cast<uint32_t>(player));
    const int32_t mana = static_cast<int32_t>(record.mana04.Get());
    const int32_t cost = static_cast<int32_t>(record.slot10[spell] ^ key);
    const int32_t price = (flags & 1u) != 0 ? 0 : cost >> ((flags >> 1) & 1u);
    if (mana < price)
        return -1;

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (!(static_cast<uint32_t>(x) < size && static_cast<uint32_t>(y) < size))
        return 0;

    if ((flags & 4u) == 0 && id > 0) {
        game::simulation::ObjectBase *caster = game::simulation::CObjectList::Instance()[id];
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(&caster->pos);
        const int dist = game::map::HexDistance(x - static_cast<int32_t>(pos & 0xFFFFu), y - (static_cast<int32_t>(pos) >> 16));
        if (Threshold(static_cast<uint32_t>(race), spell) < dist)
            return 0;
    }

    if ((flags & 0x10000000u) != 0) {
        void *net = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x20);
        const uint32_t packed = (((static_cast<uint32_t>(x) << 8) | static_cast<uint32_t>(spell)) << 8) | static_cast<uint32_t>(player);
        ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, uint32_t, uint32_t))VFUNC(net, 3))(
            net, 3, 0xC, id, packed, (flags << 16) | static_cast<uint32_t>(y));
    } else {
        int32_t tableValue = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellRadii)[race][spell + 2];
        if (tableValue < 0)
            tableValue = 0;
        else if (tableValue > 30)
            tableValue = 30;
        PriestSpellCast cast;
        cast.time = SpellDuration(race, spell);
        cast.amount = SpellAmount(race, spell);
        cast.player = player;
        cast.race = race;
        cast.x = x;
        cast.y = y;
        cast.tableValue = tableValue;
        cast.flags = flags;
        cast.id = id;
        typedef int (CC_THISCALL *SpellFn)(PriestSpellCast *);
        if (reinterpret_cast<SpellFn const *>(SpellHandlerTable())[spell + race * 8](&cast) == 0)
            return 0;
    }

    if (price > 0) {
        record.flags00 |= 1;
        record.mana04.Set(static_cast<uint32_t>(mana - price));
        const int32_t raise = static_cast<int32_t>(static_cast<uint32_t>(game::roles::settlers::CPriestRole::SpellRaiseBase() >> ((flags >> 1) & 1u)) << 8) / 100;
        int32_t percent = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellCosts)[race][spell + 2];
        if (percent < 1)
            percent = 1;
        else if (percent > 1000)
            percent = 1000;
        const int32_t limit = static_cast<int32_t>(static_cast<uint32_t>(game::roles::settlers::CPriestRole::SpellLimitBase() + 100) *
                                                   static_cast<uint32_t>(percent)) / 100;
        int32_t next = cost;
        if (raise > 0) {
            next = static_cast<int32_t>(static_cast<uint32_t>(
                (static_cast<int32_t>(static_cast<uint32_t>(raise) * static_cast<uint32_t>(cost)) >> 8)) + static_cast<uint32_t>(cost));
            if (next == cost)
                next += 1;
            if (next > limit)
                next = limit;
        }
        record.slot10[spell] = key ^ static_cast<uint32_t>(next);
    }

    const uint32_t mixKey = 0xBDBDBE07u - static_cast<uint32_t>(spell) * 0x38567497u;
    record.spellCount30[spell] = ((mixKey ^ record.spellCount30[spell]) + 1) ^ mixKey;

    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    ai->CallEvent(1u, player, spell, static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x)));

    game::script::CGameScriptManager *script = game::script::CGameScriptManager::OfGameRun();
    if (script != nullptr && *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(script) + 0x5F4) > 0)
        script->FireEvent(0x16, player, spell, x, y);
    return 1;
}

/* 0x4B4DC0 (thiscall, five arguments; ret 0x14): see PriestSpellCast.hpp. foundX and foundY of the search give the cell of
   the effect. */
int32_t PriestSpellCast::AffectInArea(uint32_t playerMask, uint32_t classBits, game::simulation::ObjectFlags effectBit,
                                      int32_t unitEffect, int32_t areaEffect)
{
    game::map::SpiralSearch search;
    search.index = 0;
    search.x = x;
    search.y = y;
    search.count = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(tableValue));
    search.mask = playerMask;
    search.limit = classBits;

    int32_t affected = 0;
    game::simulation::ObjectBase *found;
    while (static_cast<uint8_t>(search.Step(&found)) != 0) {
        if (found->HasFlag(effectBit))
            continue;
        found->AddFlag(effectBit);
        game::simulation::CLogic::Current()->futureEvents->CallSchedule(FutureEventKind::Slot1, static_cast<uint32_t>(time), static_cast<uint32_t>(found->id), 0u,
            game::simulation::Bits(effectBit));
        if (unitEffect != 0)
            game::simulation::CLogic::Current()->effects->PlaceResourceEntry(unitEffect, 0, search.foundX, search.foundY, 0, 0, 0);
        if (++affected >= amount)
            break;
    }
    if (affected > 0 && areaEffect != 0)
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(0, areaEffect, x, y, 0, 0, 0);
    return affected;
}

/* 0x4B6260 (thiscall, no argument; ret 0): see PriestSpellCast.hpp */
int32_t PriestSpellCast::TurnEnemiesIntoAnimals()
{
    game::map::SpiralSearch search;
    search.index = 0;
    search.x = x;
    search.y = y;
    search.count = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(tableValue));
    search.mask = game::ai::AIMaskTables::SearchMasks()[player];
    search.limit = 8;

    int32_t killed = 0;
    game::simulation::ObjectBase *found;
    while (static_cast<uint8_t>(search.Step(&found)) != 0) {
        const uint32_t variant = (game::CGameType::Running().NextRandom() >> 16) & 3;
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(0x38, 0, found->pos.X(), found->pos.Y(),
                                                                         static_cast<int32_t>(variant), 0, 0);
        found->RemoveFlag(game::simulation::ObjectFlags::Visible);
        game::simulation::CMapObjectMgr::Current()->Kill(found->id, 0);
        game::animals::CAnimalManager::Instance().CountQuotaAndNotify(search.foundX, search.foundY);
        if (++killed >= amount)
            break;
    }
    return killed;
}

/* 0x4B6D30 (cdecl, two arguments: the race kind and the index; ret 0): see the header. The result is eax, which Slot7 and LogicStep
   read. */
int32_t CPriestRole::Threshold(uint32_t kind, int32_t index)
{
    if ((kind == 2 && index == 4) || (kind == 4 && index == 7))
        return 0x800;
    const int32_t value = CPriestRole::ThresholdValue();
    if (value < 5)
        return 5;
    if (value > 50)
        return 50;
    return value;
}


/* 0x451EC0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load), see the header.
   The byte +0x30 is copied from the stale stream slot (BUGS.md row 140). The EH cleanup frame of the original (0x5B3634) is
   not rebuilt: it frees a partly read list when a read throws. */
CPriestRole &CPriestRole::Load(io::stream::TextReader &stream)
{
    ISelectableSettlerRole::Load(stream);
    queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
    selectedSpell = -1;

    unsigned version = 0;
    stream >> &version;
    if (version == 2)
        stream >> &selectedSpell;
    else if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity);
    }
    return *this;
}

/* 0x452490 (thiscall, one argument: the settler; ret 4). The settler's list head is at +0x58 (its second dword is the
   end node), the cursor at +0x5C. A cursor at the end restarts at the first node (0 without a list), clears the target,
   and runs the logic step; otherwise the cursor moves on, and the logic step runs unless it is at the end now. */
void CPriestRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskList *head = mover.taskList;
    game::tasks::EntityTaskNode *endNode = head ? head->sentinel : nullptr;
    game::tasks::EntityTaskNode *cur = mover.task;

    if (cur != endNode) {
        game::tasks::EntityTaskNode *next = cur->next;
        mover.task = next;
        if (next != endNode) {
            LogicStep(settler);
            return;
        }
    }

    /* the end of the queue: the cursor goes to the first node of the list (0 without a list) and the target is cleared */
    if (head != nullptr)
        mover.task = endNode->next;
    else
        mover.task = nullptr;
    selectedSpell = -1;
    LogicStep(settler);
}

/* 0x451E80 (slot 18, thiscall, no arguments; ret 0): the role id, see the header */

/* 0x451E90 (slot 0, thiscall, no arguments; ret 0) */
uint32_t CPriestRole::Slot0Value() const
{
    return game::roles::settlers::CPriestRole::GlobalSlot0Value();
}

/* 0x4520C0 (slot 3, thiscall, one argument; ret 4) */
void CPriestRole::WalkRegister(void *arg)
{
    reinterpret_cast<game::movement::CWalking *>(arg)->Reregister();
}

/* 0x4521E0 (thiscall, one argument: the settler; ret 4) */
void CPriestRole::LogicStep(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch (state) {
    case PRIEST_STATE_START: {
        /* 0x4522F5: walk to the stored target when it is set, then the base step */
        MovingOf(settler).frame = 1;
        if (stepX > 0 || stepY > 0)
            game::roles::ISettlerRole::SetTargetPos(settler, stepX, stepY);
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_WALK: {
        /* 0x45233F: the walk on: the position moves by the (x, y) offset of the role; then the distance check */
        MovingOf(settler).frame = 1;
        const game::map::MapPosition at(targetPos);
        int newPos = game::map::MapPosition::Pack(at.X() + stepX, at.Y() + stepY);
        targetPos = newPos;
        game::roles::ISettlerRole::WalkSettler(settler, newPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;

        if (selectedSpell != -1) {
            int threshold = Threshold(static_cast<unsigned>(settler->Race()), selectedSpell);
            game::map::MapPosition here(targetPos);
            int dx = here.X() - settler->pos.X();
            int dy = here.Y() - settler->pos.Y();
            if (S4R_HexDistance(dx, dy) <= threshold) {
                ReleaseStep(settler);
                return;
            }
        }

        /* the original divides the byte span of the event vector by 12, not 24: the same truth for whole records */
        if (MovingOf(settler).events.Size() != 0) {
            goalFlags = (int8_t)0x88;
            settler->RegisterForLogicUpdate(1);
            return;
        }
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_HALT: {
        /* 0x452408: back to the stored previous position, the target is cleared, the base step */
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, prevPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        selectedSpell = -1;
        BaseStep(settler);
        return;
    }

    case PRIEST_STATE_CHECK: {
        /* 0x45225A: the distance check of the role's position against the table of the target; */
        bool ok = false;
        if (selectedSpell >= 0 && selectedSpell < 8) {
            int kind = settler->Player();
            ok = CastSpell(kind, selectedSpell, targetPos.X(), targetPos.Y(), 0x10000000,    /* 0x4B6E50 */
                             (int)settler->id) > 0;
        }
        selectedSpell = -1;
        if (ok) {
            MovingOf(settler).action = game::EntityAction::InPlace;
            settler->RegisterForLogicUpdate((int)(uint8_t)frames);
            game::map::MapPosition here(targetPos);
            int dx = here.X() - settler->pos.X();
            int dy = here.Y() - settler->pos.Y();
            MovingOf(settler).heading = static_cast<game::map::Heading>(S4R_HexSector(dx, dy));
        } else {
            game::roles::GoalTable::SendOwnGoal(settler);
        }
        return;
    }

    case PRIEST_STATE_RANDOM: {
        /* 0x452225: a random step of 1 to 16 (the RNG seed), the settler's byte 0x46 cleared */
        MovingOf(settler).action = game::EntityAction::None;
        unsigned seed = NextSeed();
        settler->RegisterForLogicUpdate((int)(((seed >> 16) & 0xF) + 1));
        return;
    }

    case PRIEST_STATE_OBJECT: {
        /* 0x452436: the object of the role (word at +0x20) is told the settler's id (slot 32); the target is cleared */
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_STATE))(target, (int)settler->id);
        selectedSpell = -1;
        return;
    }

    default:
        return;
    }
}

/* 0x4520D0 (thiscall, one argument: the event; ret 4) */
void CPriestRole::Assign(game::roles::RoleEvent *ev)
{
    settlerId = (uint16_t)ev->subType;
    ev->flags |= 0x32000;
    reinterpret_cast<game::movement::CWalking *>(ev)->Reregister();
    selectedSpell = -1;
}

/* 0x452510 (thiscall, two arguments: the settler, the event; ret 8) */
void CPriestRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    switch (ev->type) {
    case PRIEST_EVENT_GOAL_CHECK: {
        /* 0x452589 */
        selectedSpell = (int)ev->subType;
        SetTarget(settler, (int)ev->flags);
        GoalTable::Send(settler, settler->Race(), 0xC3);
        return;
    }

    case PRIEST_EVENT_SEND: {
        /* 0x45278D */
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::SettlerGoal);
        const game::RaceKind kind = settler->Race();
        GoalTable::Send(settler, kind, settler->type);
        state = 0x1B;
        NotifyGui(0x15, settler->Player(), settler->id, (int)ev->objectId);
        selectedSpell = -1;
        return;
    }

    case PRIEST_EVENT_CALL: {
        /* 0x452538: only the call with sub-type 13 is a goal; the others clear the target */
        if (ev->subType != PRIEST_EVENT_CALL_SUB) {
            selectedSpell = -1;
            return;
        }
        if (game::roles::CEventHelper::Take(reinterpret_cast<game::roles::ISettlerRole *>(this), settler, ev))
            return;
        int x = (int)(ev->entity & 0xFFFF);
        int y = (int)ev->entity >> 16;
        game::roles::ISettlerRole::SetTargetPos(settler, x, y);
        GoalTable::Send(settler, settler->Race(), 0xFC);
        selectedSpell = -1;
        return;
    }

    case PRIEST_EVENT_OBJECT: {
        /* 0x4525CC: the goal of an object; when the object refuses, the settler gets the goal of its word 0C */
        const game::RaceKind kind = settler->Race();
        uint8_t *entry = GoalTable::Entry(kind, settler->type);
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        int result = ((int (CC_THISCALL *)(void *, int, int))VFUNC(target, OBJECT_VT_CHECK))(target, 1, (int)settler->id);
        bool ok = result != 0 && target->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
        if (!ok) {
            settler->AddFlag(ObjectFlags::SettlerGoal);
            GoalTable::Send(settler, kind, settler->type);
            selectedSpell = -1;
            return;
        }
        SetTarget(settler, result);
        GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
        if ((int)(settler->Player()) == game::CPlayerManager::LocalPlayer())
            game::CInputProcessor::Instance().RemoveId((int)settler->id);
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_GOAL))(target, (int)settler->id);
        settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable);
        NotifyManagerSlot7((int)settler->id);
        NotifyGui(0x12, settler->Player(), (int)settler->id, (int)targetId);
        selectedSpell = -1;
        return;
    }

    case PRIEST_EVENT_WALK: {
        /* 0x452717: the walk to the position (x, y in the event's object id) */
        game::simulation::CSettlers::Instance().Report((int)settler->id, (int)(ev->objectId & 0xFFFF), (int)(ev->objectId >> 16));
        settler->Reregister();
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
        state = 0x1B;
        NotifyGui(0x15, settler->Player(), (int)settler->id, (int)targetId);
        targetId = 0;
        selectedSpell = -1;
        return;
    }

    default:
        /* other events: the settler gets the flag 0x80000000 (the event is passed on) */
        settler->AddFlag(ObjectFlags::EventPending);
        return;
    }
}

/* 0x452030 (slot 1, thiscall, one argument: the stream; ret 4). Steps, as the original: 1. the base dump 0x452D30
   (ISelectableSettlerRole::Dump, called directly); 2. ' ', 2 (unsigned), ' '; 3. ' ', the target (int), ' '; 4. ' ', the
   queue's count (unsigned), ' '; 5. each entry of the queue (the sentinel at +0x34, circular) gets its own virtual slot 1
   (CEntityTask::Write, the vtable of the 0x18-byte task at node +0x08) with the stream, in list order. */
void CPriestRole::Dump(io::stream::TextWriter &stream)
{
    ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << selectedSpell << ' ';
    stream << ' ' << queue.size << ' ';
    game::tasks::EntityTaskNode *sentinel = queue.sentinel;
    for (game::tasks::EntityTaskNode *node = sentinel->next; node != sentinel; node = node->next) {
        game::tasks::CEntityTask *task = &node->record;
        task->Write(stream);
    }
}

}
}
}

/* 0x451D90: thunk to CPriestRole::DestroyBody (thiscall, ret 0) */
CC_THISCALL void S4R_CPriestRole_DestroyBody(game::roles::settlers::CPriestRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B6D30: thunk to CPriestRole::Threshold (cdecl, ret 0; returns the eax of the original) */
CC_CDECL int32_t S4R_CPriestRole_Threshold(uint32_t kind, int32_t index)
{
    const int32_t result = game::roles::settlers::CPriestRole::Threshold(kind, index);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CPriestRole_QueueStep(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CPriestRole_LogicStep(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL void S4R_CPriestRole_Assign(game::roles::settlers::CPriestRole *self, game::roles::RoleEvent *ev)
{
    self->Assign(ev);
}

CC_THISCALL void S4R_CPriestRole_HandleEvent(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL int S4R_CPriestRole_RoleId(game::roles::settlers::CPriestRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CPriestRole_Dump(game::roles::settlers::CPriestRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
}

CC_THISCALL game::roles::settlers::CPriestRole *S4R_CPriestRole_ScalarDelete(game::roles::settlers::CPriestRole *self, unsigned flags)
{
    return self->ScalarDelete(flags);
}

CC_THISCALL uint32_t S4R_CPriestRole_Slot0Value(game::roles::settlers::CPriestRole *self)
{
    return self->Slot0Value();
}

CC_THISCALL void S4R_CPriestRole_WalkRegister(game::roles::settlers::CPriestRole *self, void *arg)
{
    self->WalkRegister(arg);
}

CC_THISCALL int S4R_CPriestRole_OwnSelectionMark(game::roles::settlers::CPriestRole *self, int unused)
{
    return static_cast<int>(self->OwnSelectionMark());
}

void *CC_THISCALL S4R_CPriestRole_Load(game::roles::settlers::CPriestRole *self, void *stream)
{
    (::new (self) game::roles::settlers::CPriestRole)->Load(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* walker type of the priest (the first argument of 0x5257F0) */
#define PRIEST_WALKER_TYPE 0

/* 0x452100 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with type 0
   and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with (-1, 0) and
   returns the walker. The this pointer is not read. */
void *game::roles::settlers::CPriestRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(PRIEST_WALKER_TYPE, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

void *CC_THISCALL S4R_CPriestRole_MakeWalker(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    void *walker = self->MakeWalker(settler);
    S4R_NO_TAIL_JUMP();
    return walker;
}

/* 0x452130 (slot 7, thiscall, one argument: the settler; ret 4). The original, by the role's state byte (+4):
   state 6: the settler's step remaining (+0x45, a byte of the MovingEntity) is set to 0; the base step (slot 4, BaseStep)
            runs with the settler; then, when the target (+0x3C) is not -1, the threshold 0x4B6D30(kind, target) is compared
            with the distance from the target position (+0x18) to the settler's position (+0x18 of the settler):
            when the distance is greater (jg), the queue step (slot 9, QueueStep) runs with the settler.
   state 0x10: the goal table entry GoalTable::Lookup(the table at 0xA32A24, kind = settler's byte +0x20 & 0xF, the settler's
            type word +0x0C) is pushed with the word again; the settler's slot 28 (+0x70) runs with (the value, the word).
            The original pushes the word twice: the second copy is the callee's second argument (its ret 8 takes both).
   Other states: nothing. */
void game::roles::settlers::CPriestRole::Slot7(game::simulation::ObjectBase *settler)
{
    if (state == 6) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        if (selectedSpell != -1) {
            int threshold = Threshold(static_cast<unsigned>(settler->Race()), selectedSpell);
            game::map::MapPosition here(targetPos);
            int dx = here.X() - settler->pos.X();
            int dy = here.Y() - settler->pos.Y();
            if (S4R_HexDistance(dx, dy) <= threshold)      /* 0x4521C2: jg skips the call */
                ReleaseStep(settler);
        }
    } else if (state == 0x10) {
        int value = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(),
                                                   settler->Race(), settler->type);
        settler->CallSetGoal(value, settler->type);
    }
}

CC_THISCALL void S4R_CPriestRole_Slot7(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler)
{
    self->Slot7(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B4DC0: thunk to PriestSpellCast::AffectInArea (thiscall, ret 0x14) */
CC_THISCALL int32_t S4R_PriestSpellCast_AffectInArea(game::roles::settlers::PriestSpellCast *self, uint32_t playerMask,
                                                     uint32_t classBits, uint32_t effectBit, int32_t unitEffect, int32_t areaEffect)
{
    const int32_t result = self->AffectInArea(playerMask, classBits, static_cast<game::simulation::ObjectFlags>(effectBit),
                                              unitEffect, areaEffect);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B6260: thunk to PriestSpellCast::TurnEnemiesIntoAnimals (thiscall, ret 0) */
CC_THISCALL int32_t S4R_PriestSpellCast_TurnEnemiesIntoAnimals(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->TurnEnemiesIntoAnimals();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B6E50 (cdecl, six arguments; ret 0; returns eax) */
CC_CDECL int32_t S4R_CPriestRole_CastSpell(int32_t player, int32_t spell, int32_t x, int32_t y, uint32_t flags, int32_t id)
{
    const int32_t result = game::roles::settlers::CPriestRole::CastSpell(player, spell, x, y, flags, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B7230 (cdecl, two arguments; ret 0) */
CC_CDECL int32_t S4R_CPriestRole_SpellDuration(int32_t race, int32_t spell)
{
    const int32_t result = game::roles::settlers::CPriestRole::SpellDuration(race, spell);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B71A0 (cdecl, two arguments; ret 0) */
CC_CDECL int32_t S4R_CPriestRole_SpellAmount(int32_t race, int32_t spell)
{
    const int32_t result = game::roles::settlers::CPriestRole::SpellAmount(race, spell);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *const *game::roles::settlers::CPriestRole::SpellHandlerTable()
{
    static void *const table[] = {
        /* race 0 */
        reinterpret_cast<void *>(&S4R_PriestSpellCast_CreatePresents),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertGoods),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_AddFish),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertTerrain),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_MarkOwnUnitsBit21),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_StrikeWithLightning),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertEnemySoldiers),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_AddOre),
        /* race 1 */
        reinterpret_cast<void *>(&S4R_PriestSpellCast_CreatePresents),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertGoods),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_SummonAnimals),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertTerrain),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_StunEnemies),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_MarkOwnUnitsBit20),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_MarkEnemiesBit22),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_StrikeBuilding),
        /* race 2 */
        reinterpret_cast<void *>(&S4R_PriestSpellCast_CreatePresents),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertGoods),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_MarkPlants),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertTerrain),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_TeleportEnemies),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_TurnEnemiesIntoAnimals),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_UpgradeSoldiers),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_PlantDecorations),
        /* race 3 */
        reinterpret_cast<void *>(&S4R_PriestSpellCast_NoSpell),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_NoSpell),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_UpdateDecoArea),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_NoSpell),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_NoSpell),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_NoSpell),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_NoSpell),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_TeleportPile),
        /* race 4 */
        reinterpret_cast<void *>(&S4R_PriestSpellCast_CreatePresents),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertGoods),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_FillMinePiles),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ConvertTerrain),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_ShieldMilitaryBuildings),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_MarkOwnPlayerUnitsBit27),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_DisarmEnemies),
        reinterpret_cast<void *>(&S4R_PriestSpellCast_RevealArea),
    };
    return table;
}
