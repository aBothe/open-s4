/**
 * @file CAIPlayerAI.cpp
 * @brief CAIPlayerAI (namespace game::ai): vtable 0x5F6924, no base; Load, Save, Tick, NoOpSlot5, Release and DtorBody rebuilt.
 * @details
 *   Load (slot 0, 0x50D520) and Save (slot 1, 0x50D5E0), both stdcall (object, stream), ret 8. The object is made of eight embedded
 *   sub-objects (+0x68, +0x80, +0xD0, +0x120, +0x170, +0x1C0, +0x210, +0x238) whose own Load and Save stay original and are called
 *   through their vtables.
 *   Load: tag 0xA5910000, version (1 or 2), tag 0xA5910002, parts A to E, then for version 2 parts F, G and H, then tag 0xA5910001.
 *   Save: the same tags, version 2, all eight parts.
 *   Tick (slot 4, 0x50D4C0, stdcall with the object, ret 4): calls StepItems, 0x50D0D0 and ApplyNodes on this, then slot 1
 *   of the embedded object at +0x1C with (the game tick, 0x1FF), then slot 1 of each pointer of the list (count at +0x48, items from
 *   +0x4C), each with the item as its stdcall argument.
 *   NoOpSlot5 (slot 5, 0x50D510, thiscall, ret 0): a no-op.
 *   Release (slot 3, 0x50C890, stdcall, ret 4): when the player is not null, DtorBody runs on it, then the object's index
 *   ((player - 0x7D9074) / 692, nodes of 692 bytes at 0x7D9074) is pushed on the free list headed at 0x7D9070 (CAIPlayerAI::ReleaseHead()).
 *   DtorBody (0x50CBA0, the non-deleting destructor body): sets the vtables 0x5F6930 and 0x5F6924 and the sub-object vtable 0x5F6988
 *   at +0x23C; calls 0x514720 on +0x23C, +0x1C4, +0x174, +0x124, +0xD4, +0x84; 0x5030F0 on +0x214; game_delete (0x5AFEF6) on the
 *   pointer at +0x78; clears +0x78..+0x80; calls slot 0 of each list item (count at +0x48, items at +0x4C) and clears the list; then the
 *   scheduler DtorBody 0x5031F0 on +0x1C. The exception frame is reproduced: the unwind map (0x618270) is UnwindDtorBodyFrom.
 *   Open: the sub-object offsets used by DtorBody (+0x84 to +0x23C) do not match the Load/Save list (+0x68 to +0x238); unresolved.
 *   StepItems (0x50CF40) and ApplyNodes (0x50D470) are rebuilt here; 0x50D0D0 is not rebuilt. The list item type of ApplyNodes is not named yet.
 */

/*
 * CAIPlayerAI.cpp - the AI of one player (CAIPlayerAI.hpp). Rebuilt: Load and Save, the stream's tags and the version, and
 * the calls of the eight sub-objects. The sub-objects are called through their own vtables as stdcall (the object, then
 * the stream). The stream is called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check or read a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x10  write bytes (stream, pointer, size)   (only the sub-object G is saved this way)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * Load's sub-objects: vtable +0 for the parts A to F and H, +0xC for the part G (F, G and H only at version 2 or more);
 * Save's: +4 for the parts A to F and H, +0x10 for G.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/players/CAIPlayerAI.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/ai/AIConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/ai/ObjectKindSectorKey.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"
#include "game/ai/agents/CAIAgentGlobalSuicideMission.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "msvc6_heap.h"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/players/CAIFreeObjectChain.hpp"
#include "game/ai/players/CAIDarkTribePlayerAI.hpp"
#include "game/ai/players/CAINormalPlayerAI.hpp"
#include "game/CPlayerManager.hpp"
#include "game/RaceKind.hpp"

namespace {

/* the value lists of each race, ended by 0 (the pointer tables 0x65F188 and 0x65F1B4 of the original) */
uint32_t kFirstValuesRace0[15] = {29, 30, 31, 32, 33, 34, 35, 36, 37, 44, 45, 49, 47, 46, 0};
uint32_t kFirstValuesRace1[15] = {29, 30, 31, 32, 33, 34, 38, 39, 40, 44, 45, 49, 47, 46, 0};
uint32_t kFirstValuesRace2[15] = {29, 30, 31, 32, 33, 34, 41, 42, 43, 44, 45, 49, 47, 46, 0};
uint32_t kFirstValuesRace3[5] = {52, 29, 32, 54, 0};
uint32_t kFirstValuesRace4[15] = {29, 30, 31, 32, 33, 34, 61, 62, 63, 44, 45, 49, 47, 46, 0};
uint32_t kSecondValues[6] = {1, 2, 3, 4, 5, 0};
uint32_t kNoValues[1] = {0};
uint32_t *const kFirstValueLists[5] = {kFirstValuesRace0, kFirstValuesRace1, kFirstValuesRace2, kFirstValuesRace3, kFirstValuesRace4};
uint32_t *const kSecondValueLists[5] = {kSecondValues, kSecondValues, kSecondValues, kNoValues, kSecondValues};

} /* namespace */

using game::ai::players::CAIPlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5910000;
const uint32_t kTagVersion2 = 0xA5910002;
const uint32_t kTagEnd = 0xA5910001;

} /* namespace */

namespace game::ai::players {

/* 0x50D520 (ret 8): slot 0, Load. Tag, version (1 or 2), tag, the parts A to F (vtable +0), and, for version 2 or more,
   the parts G (vtable +0xC) and H (vtable +0); then the end tag.

   OPEN, unexplained (investigated 2026-12-20 on 2-building-test.map, loaded with S4REBUILD_MAP): the body matches the original,
   and this function never runs at the start of a map (a log line at its entry never appeared; the direct callers are the rebuilt
   CAIDarkTribePlayerAI::Load / CAINormalPlayerAI::Load, which are not called either). Yet leaving out its hook (S4REBUILD_SKIP
   with the full name "players::CAIPlayerAI::Load (slot 0)", kHooks index 3150) changes the rendering:
     - in about half of the runs with all hooks, some buildings (mines, the oil press neighbours) are not drawn; with only this
       hook left out, all buildings were drawn in 8 of 8 automated runs (screenshot after 55 s). Leaving out the neighbouring Save
       hook (index 3151) did not help: 3 of 8 runs lost buildings, like with all hooks (4 of 8);
     - the output and input piles of production buildings (oil bags, sunflowers) were not drawn with all hooks and were drawn with
       this hook left out (user's visual check, every valid run, about 10 vs 8).
   The simulation is identical in both cases (the seed trace of 11 lines matches), the graphics files are loaded in the same
   order (Log\Trace*.txt), and the calls of the building image lookup 0x586370 are identical. The 5 bytes patched at 0x50D520 are
   not shared with another hook and no code jumps into them. The cause is not found; do not assume the piles or buildings
   problem is in this function's code. See BUGS.md. */
void CC_STDCALL CAIPlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    const uint32_t version = stream.ReadIndex(1, 2);
    stream.ReadDwordExpect(kTagVersion2);

    events.Load(stream);
    taskForce84.Load(stream);
    taskForceD4.Load(stream);
    taskForce124.Load(stream);
    taskForce174.Load(stream);

    if (version >= 2) {
        taskForce1C4.Load(stream);
        suicideAgent.Load(stream);
        suicideSquad.Load(stream);
    }

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x50D5E0 (ret 8): slot 1, Save. Tag, version 2, tag, the parts A to F, G and H (vtable +4, G with +0x10), then the end
   tag. */
void CC_STDCALL CAIPlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 2;
    stream.WriteTag(kTagVersion2);

    events.Save(stream);
    taskForce84.Save(stream);
    taskForceD4.Save(stream);
    taskForce124.Save(stream);
    taskForce174.Save(stream);
    taskForce1C4.Save(stream);
    suicideAgent.Save(stream);
    suicideSquad.Save(stream);

    stream.WriteTag(kTagEnd);
}

/* 0x50D4C0 (slot 4): the base tick. StepItems, 0x50D0D0 (not rebuilt) and ApplyNodes are called on this with no arguments
   (thiscall). The embedded object at kTickPart gets (the game tick, 0x1FF) through its slot 1, then each pointer of
   the list is called through its slot 1 with the element as its stdcall argument. */
void CC_STDCALL CAIPlayerAI::Update()
{
    const uint32_t tick = game::ai::CAIMain::GameTick();
    StepItems();
    ProcessEvents();
    ApplyNodes();

    scheduler.CallTick(tick, 0x1FF);

    const int32_t count = listCount;
    for (int32_t i = 0; i < count; ++i)
        sectorList[i]->Update();
}

/* 0x50D510 (slot 2): ret, no body. */
void CAIPlayerAI::Initialize()
{
}


/* 0x50CF40 (thiscall, no arguments; ret 0): CAISectorAI::ResolvePosition (0x510740; the listing calls its jmp thunk 0x510430) runs
   on each element of the items list, each element being a CAISectorAI. The count is read once; a count of zero or less runs
   nothing (signed, as the original's jle). */
void CAIPlayerAI::StepItems()
{
    const int32_t count = listCount;
    for (int32_t i = 0; i < count; ++i)
        sectorList[i]->ResolvePosition();
}

/* 0x50CF60 (thiscall, three stack arguments: id, kind, word; ret 0xC): the list items (each a CAISectorAI) are scanned from
   the first; the first whose sectorNumber equals word gets NotifyItem(id, kind) (0x510460) and the scan ends. */
/* 0x50D010 (thiscall; ret 4; al = result): true when an item of the list has sectorNumber equal to number. The count is read
   signed; an empty or negative count gives false. */
bool CAIPlayerAI::ContainsSectorNumber(uint32_t number)
{
    const int32_t count = listCount;
    for (int32_t i = 0; i < count; ++i) {
        if (sectorList[i]->sectorNumber == number)
            return true;
    }
    return false;
}

void CAIPlayerAI::NotifySector(uint32_t id, uint32_t kind, uint32_t word)
{
    const int32_t count = listCount;
    for (int32_t i = 0; i < count; ++i) {
        game::ai::sectors::CAISectorAI *sector = sectorList[i];
        if (sector->sectorNumber == word) {
            sector->NotifyItem(id, kind);
            return;
        }
    }
}

/* 0x50D470 (thiscall, no arguments; ret 0): for each member of taskForce84, the next node and the id (the zero-extended word
   at +0) are read first. ObjectKindAndSectorKey (0x508520) gives the kind nibble of the id and the low word of its entry; then
   NotifySector (0x50CF60) runs with (id, kind, word). */
void CAIPlayerAI::ApplyNodes()
{
    game::ai::taskforce::CAITaskForceMember *node = taskForce84.childHead;
    while (node != nullptr) {
        game::ai::taskforce::CAITaskForceMember *const next = node->next;
        const uint32_t id = node->id;
        uint32_t kind = 0;
        uint32_t word = 0;
        game::ai::ObjectKindAndSectorKey(id, &kind, &word);
        NotifySector(id, kind, word);
        node = next;
    }
}

/* 0x50CBA0 (thiscall, no arguments; ret 0): the destructor body. The original keeps its state in the frame at [esp+0x1C]
 * (-1 when no member is pending). unwindState is that state: the guard runs UnwindDtorBodyFrom(unwindState) when a throw leaves
 * the body, and on the normal path the state is -1 by then, so the guard does nothing. The state k is set before the member of
 * state k is destroyed. The vptr writes and the sub-object calls are those of the original. */
CAIPlayerAI::~CAIPlayerAI() noexcept(false)
{
    int32_t unwindState = -1;
    msvc6::UnwindGuard onThrow([this, &unwindState] { UnwindDtorBodyFrom(unwindState); });

    unwindState = 8;
    suicideSquad.CAITaskForce::DtorBody();
    unwindState = 7;
    S4R_CAIAgent_DtorBody(&suicideAgent);
    unwindState = 6;
    taskForce1C4.DtorBody();
    unwindState = 5;
    taskForce174.DtorBody();
    unwindState = 4;
    taskForce124.DtorBody();
    unwindState = 3;
    taskForceD4.DtorBody();
    unwindState = 2;
    taskForce84.DtorBody();

    /* still state 2 in the original: the event items are freed inline, the same as the unwind action of state 2 */
    FreeEventItems();

    unwindState = 0;
    ReleaseListItems();

    unwindState = -1;
    S4R_CAIScheduler_DtorBody(&scheduler);
}

/* 0x618270 (the unwind map of the frame of 0x50CBA0, the states 8 to 0): the state k is unwound to k-1 by its action, the walk ends
 * at -1. The actions (the listing is 0x5BA710 to 0x5BA780): state 8 destroys +0x214, 7 +0x1C4, 6 +0x174, 5 +0x124, 4 +0xD4,
 * 3 +0x84, 2 the event items, 1 the list, 0 the scheduler +0x1C. */
void CAIPlayerAI::UnwindDtorBodyFrom(int32_t state)
{
    for (; state >= 0; --state) {
        switch (state) {
        case 8:
            S4R_CAIAgent_DtorBody(&suicideAgent);
            break;
        case 7:
            taskForce1C4.DtorBody();
            break;
        case 6:
            taskForce174.DtorBody();
            break;
        case 5:
            taskForce124.DtorBody();
            break;
        case 4:
            taskForceD4.DtorBody();
            break;
        case 3:
            taskForce84.DtorBody();
            break;
        case 2:
            FreeEventItems();
            break;
        case 1:
            ReleaseListItems();
            break;
        default:
            S4R_CAIScheduler_DtorBody(&scheduler);
            break;
        }
    }
}

/* the event items' block is freed (game_delete, 0x5AFEF6), then first, last and end are zeroed (0x507B70 on the object at +0x6C,
 * whose dword +0xC is eventItems.first) */
void CAIPlayerAI::FreeEventItems()
{
    game_delete(events.items.first);
    events.items.first = nullptr;
    events.items.last = nullptr;
    events.items.end = nullptr;
}

/* the list at +0x48: each item gets slot 0 (stdcall, the item as its argument) and its slot is zeroed; the count is read on every
 * pass, as the original does; the count is zeroed at the end (the loop of 0x50CBA0's state 0 and 0x50D6A0) */
void CAIPlayerAI::ReleaseListItems()
{
    for (int32_t i = 0; i < listCount; ++i) {
        sectorList[i]->Release();
        sectorList[i] = nullptr;
    }
    listCount = 0;
}

/* 0x50C890 (slot 0): the destructor body, then the node's index in the pool (692 bytes a node) is pushed onto the free list
   (node field a = -1, field b = the old head, the old head's field a = the new index). The links overwrite the two vptrs. The
   original's null test is in the hook thunk. */
void CC_STDCALL CAIPlayerAI::Release()
{
    const int32_t index = static_cast<int32_t>(reinterpret_cast<uintptr_t>(this) - CAIPlayerAI::PoolBase()) /
                          static_cast<int32_t>(CAIPlayerAI::kPoolStride);
    this->CAIPlayerAI::~CAIPlayerAI();

    CAIPlayerAI::PoolPrev(index) = -1;
    CAIPlayerAI::PoolNext(index) = CAIPlayerAI::ReleaseHead();
    if (CAIPlayerAI::ReleaseHead() >= 0) {
        CAIPlayerAI::PoolPrev(CAIPlayerAI::ReleaseHead()) = index;
    }
    CAIPlayerAI::ReleaseHead() = index;
}

/* 0x50C4C0 (cdecl, no arguments; ret 0): InitPool (see the header). The nodes are written in index order, as the original does. */
void CAIPlayerAI::InitPool()
{
    CAIPlayerAI::ReleaseHead() = 0;
    CAIPlayerAI::PoolPrev(0) = -1;
    CAIPlayerAI::PoolNext(0) = 1;
    for (int32_t n = 1; n <= 7; ++n) {
        CAIPlayerAI::PoolPrev(n) = n - 1;
        CAIPlayerAI::PoolNext(n) = n + 1;
    }
    /* node 8 is the one past the eight pool nodes (0x7DA614 = PoolAddress(8)): its prev is the last node, its next -1 */
    CAIPlayerAI::PoolPrev(8) = 7;
    CAIPlayerAI::PoolNext(8) = -1;
}

/* the free-object test of AddFreeObjectsToSlotList: the holder record of the id (AttachRecord with flag 0) is null, or its dword at
   +8 is 0; then the id is added to the task force (AddCandidate with mode 0). Returns true when the id was added. */
static bool AddWhenFree(game::ai::taskforce::CAITaskForce *slots, uint32_t id)
{
    const game::ai::taskforce::CAITaskForceMember *record = game::ai::AttachRecord(id, 0);
    if (record != nullptr && *reinterpret_cast<const uint32_t *>(reinterpret_cast<const char *>(record) + 8) != 0)
        return false;
    slots->AddCandidate(id, 0);
    return true;
}

/* 0x50D380 (thiscall, no arguments; returns the count): AddFreeObjectsToSlotList (see the header). The chain walks are
   CAIFreeObjectChain: 0x508F00 gives the first id of a player's value (the settler lookup), 0x508F40 the next id of an id, and
   0x508E50 and 0x508EA0 the same for the second list. */
int32_t CAIPlayerAI::AddFreeObjectsToSlotList()
{
    game::ai::taskforce::CAITaskForce *const slots = &taskForce84;

    int32_t firstPass = 0;
    for (const uint32_t *value = valueList14; *value != 0; ++value) {
        for (uint32_t id = game::ai::players::CAIFreeObjectChain::FirstOfSettlerLookup(playerIndex, *value); id != 0;
             id = game::ai::players::CAIFreeObjectChain::NextAfter(id)) {
            if (AddWhenFree(slots, id))
                ++firstPass;
        }
    }

    int32_t secondPass = 0;
    for (const uint32_t *value = valueList18; *value != 0; ++value) {
        for (uint32_t id = game::ai::players::CAIFreeObjectChain::FirstOfPlayerValue(playerIndex, *value); id != 0;
             id = game::ai::players::CAIFreeObjectChain::NextAfter(id)) {
            if (AddWhenFree(slots, id))
                ++secondPass;
        }
    }
    return firstPass + secondPass;
}

/* 0x50C520 (thiscall, four stack arguments; ret 0x10). The items are those of the event queue (events.items, at +0x74). With room for one more item
 * (spare = (end - last) / 16 at least 1) the item is filled at the end and last moves on by one. Else the new block gets
 * count + grow items, where count = (last - first) / 16 (0 when there is no block) and grow = count when count is above 1, else 1;
 * the old items are copied to the block (CopyItems), the item is filled after them, the old block is freed and first, last and end
 * are set (last = block + (count + 1) items, end = block + (count + grow) items). The original's copy loops for an insert before
 * the end are not reached (the insert position is always the end), so they are not here. */
void CAIPlayerAI::Event(int32_t type, int32_t a, int32_t b, int32_t c)
{
    const CAIEventQueue::Item value = {{static_cast<uint32_t>(type), static_cast<uint32_t>(a), static_cast<uint32_t>(b),
                                        static_cast<uint32_t>(c)}};
    CAIEventQueue::Items &v = events.items;

    const int32_t spare = static_cast<int32_t>(v.end - v.last); /* in items: the original shifts the byte difference */
    if (spare >= 1) {
        CAIEventQueue::FillItems(v.last, 1, &value);
        v.last = v.last + 1;
        return;
    }

    CAIEventQueue::Item *const first = v.first;
    CAIEventQueue::Item *const last = v.last;
    const int32_t count = first != nullptr ? static_cast<int32_t>(last - first) : 0;
    const int32_t grow = (first != nullptr && count > 1) ? count : 1;

    CAIEventQueue::Item *const block = static_cast<CAIEventQueue::Item *>(game_new(static_cast<size_t>(count + grow) * 16));
    CAIEventQueue::Item *const copied = CAIEventQueue::CopyItems(first, last, block);
    CAIEventQueue::FillItems(copied, 1, &value);
    game_delete(first);
    v.end = block + (count + grow);
    v.first = block;
    v.last = block + (count + 1);
}

} /* namespace game::ai::players */

/* 0x50C520: thunk to CAIPlayerAI::Event (thiscall, four stack arguments; ret 0x10) */
void CC_THISCALL S4R_CAIPlayerAI_Event(CAIPlayerAI *self, int32_t type, int32_t a, int32_t b, int32_t c)
{
    self->Event(type, a, b, c);
    S4R_NO_TAIL_JUMP();
}

/* 0x50D380: thunk to CAIPlayerAI::AddFreeObjectsToSlotList (thiscall, no arguments; returns the count in eax) */
int32_t CC_THISCALL S4R_CAIPlayerAI_AddFreeObjectsToSlotList(CAIPlayerAI *self)
{
    const int32_t count = self->AddFreeObjectsToSlotList();
    S4R_NO_TAIL_JUMP();
    return count;
}

/* 0x50CF40: thunk to CAIPlayerAI::StepItems (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_StepItems(game::ai::players::CAIPlayerAI *self)
{
    self->StepItems();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x50D470: thunk to CAIPlayerAI::ApplyNodes (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_ApplyNodes(game::ai::players::CAIPlayerAI *self)
{
    self->ApplyNodes();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

/* 0x50CF60: thunk to CAIPlayerAI::NotifySector (thiscall, three stack arguments; ret 0xC) */
void CC_THISCALL S4R_CAIPlayerAI_NotifySector(CAIPlayerAI *self, uint32_t id, uint32_t kind, uint32_t word)
{
    self->NotifySector(id, kind, word);
    S4R_NO_TAIL_JUMP();
}

/* 0x50D010 (thiscall, one stack argument; ret 4; al = result): thunk to CAIPlayerAI::ContainsSectorNumber */
bool CC_THISCALL S4R_CAIPlayerAI_ContainsSectorNumber(CAIPlayerAI *self, uint32_t number)
{
    const bool result = self->ContainsSectorNumber(number);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50D4C0 (slot 4): thunk to CAIPlayerAI::Update. The object is the first stack argument (stdcall, ret 4). */
void CC_STDCALL S4R_CAIPlayerAI_Tick(CAIPlayerAI *self)
{
    self->CAIPlayerAI::Update();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x50D510 (slot 5): thunk to CAIPlayerAI::Initialize (thiscall, ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_NoOpSlot5(CAIPlayerAI *self)
{
    self->CAIPlayerAI::Initialize();
    S4R_NO_TAIL_JUMP();
}

/* 0x50C910 (thiscall, the player and the flag; ret 8): the base constructor. The original's EH frame is cleanup-only (no
   catch) and is not reproduced. The sub-objects are built in the order of the original. */
CAIPlayerAI::CAIPlayerAI(int32_t player, uint32_t flag)
{
    darkTribeFlag = static_cast<uint8_t>(flag);
    playerIndex = static_cast<uint32_t>(player);

    /* the race, and the two lists of the race (the tables are arrays indexed by the race, not pointers) */
    const int32_t playerRace = S4R_CPlayerManager_Race(static_cast<uint32_t>(player));
    race = static_cast<uint32_t>(playerRace);
    valueList14 = kFirstValueLists[playerRace];
    valueList18 = kSecondValueLists[playerRace];

    ::new (static_cast<void *>(&scheduler)) game::ai::agents::CAIScheduler();

    listCount = 0;
    for (game::ai::sectors::CAISectorAI *&sector : sectorList)
        sector = nullptr;

    events.Construct();

    /* five reservoir task forces: the placement new, then CAITaskForce::Construct (player, list 1, subtype 1, 0x80000000) */
    game::ai::taskforce::CAITaskForceReservoir *const reservoirs[] =
        {&taskForce84, &taskForceD4, &taskForce124, &taskForce174, &taskForce1C4};
    for (game::ai::taskforce::CAITaskForceReservoir *reservoir : reservoirs) {
        ::new (static_cast<void *>(reservoir)) game::ai::taskforce::CAITaskForceReservoir();
        reservoir->Construct(static_cast<uint32_t>(player), 1u, 1, 0x80000000u);
    }

    ::new (static_cast<void *>(&suicideAgent)) game::ai::agents::CAIAgentGlobalSuicideMission("global suicide");

    ::new (static_cast<void *>(&suicideSquad)) game::ai::taskforce::CAITaskForceSquad();
    suicideSquad.Construct(static_cast<uint32_t>(player), 4, 0u);

    suicideAgent.SetOwner(this);

    /* the scheduler starts with the agent as its node and the values 0x96, 0x100 and 8 */
    scheduler.Init(&suicideAgent, 0x96u, 0x100u, 8u);
}

/* 0x50C910: thunk to the constructor (thiscall, two stack arguments, ret 8; returns the object) */
void *CC_THISCALL S4R_CAIPlayerAI_ConstructBase(void *object, int32_t player, uint32_t flag)
{
    void *result = ::new (object) game::ai::players::CAIPlayerAI(player, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50C740 (cdecl, two stack arguments: the player and the load stream or 0; ret 0; eax = the object): Create. The race of the
   player (S4R_CPlayerManager_Race) is 3 for a dark tribe player. The first node of the pool at CAIPlayerAI::ReleaseHead() is taken (the
   next index at its +4 becomes the head; the new head's field a is set to -1). The object is constructed when the pool gave one.
   Then Initialize (stream 0) or Load runs through the vtables. Bug of the original kept: an empty pool gives a null object, and
   the virtual call on it crashes. The original's exception frame is cleanup-only and is not reproduced. */
CAIPlayerAI *CAIPlayerAI::Create(int32_t player, io::stream::CMemStream *arg)
{
    const int32_t race = S4R_CPlayerManager_Race(static_cast<uint32_t>(player));

    void *object = nullptr;
    const int32_t head = CAIPlayerAI::ReleaseHead();
    if (head >= 0) {
        const int32_t next = CAIPlayerAI::PoolNext(head);
        CAIPlayerAI::ReleaseHead() = next;
        if (next >= 0) {
            CAIPlayerAI::PoolPrev(next) = -1;
        }
        object = CAIPlayerAI::PoolObject(head);
    }

    CAIPlayerAI *result = nullptr;
    if (object != nullptr) {
        if (game::IsRace(race, game::RaceKind::DarkTribe))
            result = ::new (object) CAIDarkTribePlayerAI(player);
        else
            result = ::new (object) CAINormalPlayerAI(player);
    }

    if (arg == nullptr)
        result->Initialize();
    else
        result->Load(*arg);
    return result;
}

/* 0x50C740 (cdecl, two stack arguments; ret 0; eax = the object): thunk to CAIPlayerAI::Create */
void *CC_CDECL S4R_CAIPlayerAI_Create(int32_t player, io::stream::CMemStream *arg)
{
    void *result = game::ai::players::CAIPlayerAI::Create(player, arg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50C890 (slot 3): thunk to CAIPlayerAI::Release (stdcall, ret 4) */
void CC_STDCALL S4R_CAIPlayerAI_Release(CAIPlayerAI *player)
{
    if (player != nullptr)
        player->CAIPlayerAI::Release();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x50C4C0: thunk to CAIPlayerAI::InitPool (cdecl, no arguments, ret 0) */
void CC_CDECL S4R_CAIPlayerAI_InitPool(void)
{
    CAIPlayerAI::InitPool();
}

/* 0x50D520: thunk to CAIPlayerAI::Load (the vtable passes the secondary base) */
void CC_STDCALL S4R_CAIPlayerAI_Load(io::ISaveChunkObject *self, io::stream::CMemStream *stream)
{
    static_cast<CAIPlayerAI *>(self)->CAIPlayerAI::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50D5E0: thunk to CAIPlayerAI::Save */
void CC_STDCALL S4R_CAIPlayerAI_Save(io::ISaveChunkObject *self, io::stream::CMemStream *stream)
{
    static_cast<CAIPlayerAI *>(self)->CAIPlayerAI::Save(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50CBA0: thunk to the destructor (thiscall, no arguments, ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_DtorBody(CAIPlayerAI *self)
{
    self->CAIPlayerAI::~CAIPlayerAI();
    S4R_NO_TAIL_JUMP();
}
