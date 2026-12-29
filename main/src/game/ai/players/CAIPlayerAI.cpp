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
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/players/CAIFreeObjectChain.hpp"
#include "game/ai/players/CAIDarkTribePlayerAI.hpp"
#include "game/ai/players/CAINormalPlayerAI.hpp"
#include "game/CPlayerManager.hpp"
#include "game/RaceKind.hpp"

using game::ai::players::CAIPlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5910000;
const uint32_t kTagVersion2 = 0xA5910002;
const uint32_t kTagEnd = 0xA5910001;

typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

/* the sub-object at offset of the player */
void *Part(CAIPlayerAI *self, uint32_t offset)
{
    return reinterpret_cast<char *>(self) + offset;
}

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
void CAIPlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    const uint32_t version = stream.ReadIndex(1, 2);
    stream.ReadDwordExpect(kTagVersion2);

    /* part A is the event queue (stdcall); parts B to F and H are task forces */
    void *partA = Part(this, CAIPlayerAI::kPartA);
    VtableSlot<PartStreamFn>(partA, 0x00)(partA, &stream);
    const uint32_t partsBtoE[] = { CAIPlayerAI::kPartB, CAIPlayerAI::kPartC, CAIPlayerAI::kPartD, CAIPlayerAI::kPartE };
    for (uint32_t offset : partsBtoE)
        static_cast<game::ai::taskforce::CAITaskForce *>(Part(this, offset))->Load(stream);

    if (version >= 2) {
        void *partF = Part(this, CAIPlayerAI::kPartF);
        static_cast<game::ai::taskforce::CAITaskForce *>(partF)->Load(stream);
        void *partG = Part(this, CAIPlayerAI::kPartG);
        static_cast<game::ai::agents::CAIAgent *>(partG)->Load(stream);
        void *partH = Part(this, CAIPlayerAI::kPartH);
        static_cast<game::ai::taskforce::CAITaskForce *>(partH)->Load(stream);
    }

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x50D5E0 (ret 8): slot 1, Save. Tag, version 2, tag, the parts A to F, G and H (vtable +4, G with +0x10), then the end
   tag. */
void CAIPlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 2;
    stream.WriteTag(kTagVersion2);

    void *partA = Part(this, CAIPlayerAI::kPartA);
    VtableSlot<PartStreamFn>(partA, 0x04)(partA, &stream);
    const uint32_t partsBtoF[] = { CAIPlayerAI::kPartB, CAIPlayerAI::kPartC, CAIPlayerAI::kPartD,
                                   CAIPlayerAI::kPartE, CAIPlayerAI::kPartF };
    for (uint32_t offset : partsBtoF)
        static_cast<game::ai::taskforce::CAITaskForce *>(Part(this, offset))->Save(stream);

    void *partG = Part(this, CAIPlayerAI::kPartG);
    static_cast<game::ai::agents::CAIAgent *>(partG)->Save(stream);
    void *partH = Part(this, CAIPlayerAI::kPartH);
    static_cast<game::ai::taskforce::CAITaskForce *>(partH)->Save(stream);

    stream.WriteTag(kTagEnd);
}

/* 0x50D4C0 (slot 4): the base tick. StepItems, 0x50D0D0 (not rebuilt) and ApplyNodes are called on this with no arguments
   (thiscall). The embedded object at kTickPart gets (the game tick, 0x1FF) through its slot 1, then each pointer of
   the list is called through its slot 1 with the element as its stdcall argument. */
void CAIPlayerAI::Tick()
{
    const uint32_t tick = game::ai::CAIMain::GameTick();
    StepItems();
    reinterpret_cast<game::ai::players::CAIDarkTribePlayerAI *>(this)->ProcessEvents();
    ApplyNodes();

    void *tickPart = reinterpret_cast<char *>(this) + kTickPart;
    reinterpret_cast<game::ai::agents::CAIScheduler *>(tickPart)->CallTick(tick, 0x1FF);

    const int32_t count = *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(this) + kListCount);
    void **items = reinterpret_cast<void **>(reinterpret_cast<char *>(this) + kListItems);
    for (int32_t i = 0; i < count; ++i) {
        void *item = items[i];
        ((void (CC_STDCALL *)(void *))VFUNC(item, 1))(item);
    }
}

/* 0x50D510 (slot 5): ret, no body. */
void CAIPlayerAI::NoOpSlot5()
{
}


/* 0x50CF40 (thiscall, no arguments; ret 0): CAISectorAI::ResolvePosition (0x510740; the listing calls its jmp thunk 0x510430) runs
   on each element of the items list, each element being a CAISectorAI. The count is read once; a count of zero or less runs
   nothing (signed, as the original's jle). */
void CAIPlayerAI::StepItems()
{
    const int32_t count = *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + kListCount);
    for (int32_t i = 0; i < count; ++i) {
        void *item = reinterpret_cast<void *const *>(reinterpret_cast<char *>(this) + kListItems)[i];
        reinterpret_cast<game::ai::sectors::CAISectorAI *>(item)->ResolvePosition();
    }
}

/* 0x50CF60 (thiscall, three stack arguments: id, kind, word; ret 0xC): the list items (each a CAISectorAI) are scanned from
   the first; the first whose sectorNumber equals word gets NotifyItem(id, kind) (0x510460) and the scan ends. */
/* 0x50D010 (thiscall; ret 4; al = result): true when an item of the list has sectorNumber equal to number. The count is read
   signed; an empty or negative count gives false. */
bool CAIPlayerAI::ContainsSectorNumber(uint32_t number)
{
    const int32_t count = *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + kListCount);
    for (int32_t i = 0; i < count; ++i) {
        const game::ai::sectors::CAISectorAI *sector =
            reinterpret_cast<game::ai::sectors::CAISectorAI *const *>(reinterpret_cast<const char *>(this) + kListItems)[i];
        if (sector->sectorNumber == number)
            return true;
    }
    return false;
}

void CAIPlayerAI::NotifySector(uint32_t id, uint32_t kind, uint32_t word)
{
    const int32_t count = *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + kListCount);
    for (int32_t i = 0; i < count; ++i) {
        game::ai::sectors::CAISectorAI *sector =
            reinterpret_cast<game::ai::sectors::CAISectorAI *const *>(reinterpret_cast<char *>(this) + kListItems)[i];
        if (sector->sectorNumber == word) {
            sector->NotifyItem(id, kind);
            return;
        }
    }
}

/* 0x50D470 (thiscall, no arguments; ret 0): for each node of the list at nodeHead, the next node and the id (the zero-extended word
   at +0) are read first. ObjectKindAndSectorKey (0x508520) gives the kind nibble of the id and the low word of its entry; then
   NotifySector (0x50CF60) runs with (id, kind, word). The node type is not named yet, so its fields are read by offset. */
void CAIPlayerAI::ApplyNodes()
{
    uint8_t *node = nodeHead;
    while (node != nullptr) {
        uint8_t *const next = *reinterpret_cast<uint8_t *const *>(node + 0x10);
        const uint32_t id = *reinterpret_cast<const uint16_t *>(node);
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
void CAIPlayerAI::DtorBody()
{
    char *const base = reinterpret_cast<char *>(this);
    int32_t unwindState = -1;
    msvc6::UnwindGuard onThrow([this, &unwindState] { UnwindDtorBodyFrom(unwindState); });

    vptr = 0x005F6930u;
    *reinterpret_cast<uint32_t *>(base + 0x04) = 0x005F6924u;

    unwindState = 8;
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart23C)->DtorBody();
    unwindState = 7;
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kDtorPart214));
    unwindState = 6;
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart1C4)->DtorBody();
    unwindState = 5;
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart174)->DtorBody();
    unwindState = 4;
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart124)->DtorBody();
    unwindState = 3;
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPartD4)->DtorBody();
    unwindState = 2;
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart84)->DtorBody();

    /* still state 2 in the original: the event items are freed inline, the same as the unwind action of state 2 */
    FreeEventItems();

    unwindState = 0;
    ReleaseListItems();

    unwindState = -1;
    S4R_CAIScheduler_DtorBody(reinterpret_cast<game::ai::agents::CAIScheduler *>(base + kDtorScheduler));
}

/* 0x618270 (the unwind map of the frame of 0x50CBA0, the states 8 to 0): the state k is unwound to k-1 by its action, the walk ends
 * at -1. The actions (the listing is 0x5BA710 to 0x5BA780): state 8 destroys +0x214, 7 +0x1C4, 6 +0x174, 5 +0x124, 4 +0xD4,
 * 3 +0x84, 2 the event items, 1 the list, 0 the scheduler +0x1C. */
void CAIPlayerAI::UnwindDtorBodyFrom(int32_t state)
{
    char *const base = reinterpret_cast<char *>(this);
    for (; state >= 0; --state) {
        switch (state) {
        case 8:
            S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kDtorPart214));
            break;
        case 7:
            reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart1C4)->DtorBody();
            break;
        case 6:
            reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart174)->DtorBody();
            break;
        case 5:
            reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart124)->DtorBody();
            break;
        case 4:
            reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPartD4)->DtorBody();
            break;
        case 3:
            reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kDtorPart84)->DtorBody();
            break;
        case 2:
            FreeEventItems();
            break;
        case 1:
            ReleaseListItems();
            break;
        default:
            S4R_CAIScheduler_DtorBody(reinterpret_cast<game::ai::agents::CAIScheduler *>(base + kDtorScheduler));
            break;
        }
    }
}

/* the event items' block is freed (game_delete, 0x5AFEF6), then first, last and end are zeroed (0x507B70 on the object at +0x6C,
 * whose dword +0xC is eventItems.first) */
void CAIPlayerAI::FreeEventItems()
{
    void *const owned78 = eventItems.first;
    game_delete(owned78);
    eventItems.first = nullptr;
    eventItems.last = nullptr;
    eventItems.end = nullptr;
}

/* the list at +0x48: each item gets slot 0 (stdcall, the item as its argument) and its slot is zeroed; the count is read on every
 * pass, as the original does; the count is zeroed at the end (the loop of 0x50CBA0's state 0 and 0x50D6A0) */
void CAIPlayerAI::ReleaseListItems()
{
    char *const base = reinterpret_cast<char *>(this);
    for (int32_t i = 0; i < listCount; ++i) {
        void **slot = reinterpret_cast<void **>(base + 0x4C + i * 4);
        void *item = *slot;
        ((void (CC_STDCALL *)(void *))VFUNC(item, 0))(item);
        *slot = nullptr;
    }
    listCount = 0;
}

/* 0x50C890 (slot 3): when the player is not null, DtorBody, then the index of the player in the table at 0x7D9074 (692 bytes
   a node) is pushed onto the free list at 0x7D9070 (node field a = -1, field b = the old head, the old head's field a = the
   new index). */
void CAIPlayerAI::Release(CAIPlayerAI *player)
{
    if (player == nullptr) {
        return;
    }
    player->DtorBody();

    const int32_t index = static_cast<int32_t>(reinterpret_cast<uintptr_t>(player) - CAIPlayerAI::PoolBase()) / 692;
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
    /* the task force at +0x84 (the sub-object of the original's AddCandidate calls) */
    game::ai::taskforce::CAITaskForce *slots =
        reinterpret_cast<game::ai::taskforce::CAITaskForce *>(reinterpret_cast<char *>(this) + 0x84);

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

/* 0x50C520 (thiscall, four stack arguments; ret 0x10). The queue is eventItems (the vector at +0x74). With room for one more item
 * (spare = (end - last) / 16 at least 1) the item is filled at the end and last moves on by one. Else the new block gets
 * count + grow items, where count = (last - first) / 16 (0 when there is no block) and grow = count when count is above 1, else 1;
 * the old items are copied to the block (CopyItems), the item is filled after them, the old block is freed and first, last and end
 * are set (last = block + (count + 1) items, end = block + (count + grow) items). The original's copy loops for an insert before
 * the end are not reached (the insert position is always the end), so they are not here. */
void CAIPlayerAI::Event(int32_t type, int32_t a, int32_t b, int32_t c)
{
    const CAIEventQueue::Item value = {{static_cast<uint32_t>(type), static_cast<uint32_t>(a), static_cast<uint32_t>(b),
                                        static_cast<uint32_t>(c)}};
    CAIEventQueue::Items &v = eventItems;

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

/* 0x50D4C0 (slot 4): thunk to CAIPlayerAI::Tick. The object is the first stack argument (stdcall, ret 4). */
void CC_STDCALL S4R_CAIPlayerAI_Tick(CAIPlayerAI *self)
{
    self->Tick();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x50D510 (slot 5): thunk to CAIPlayerAI::NoOpSlot5 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_NoOpSlot5(CAIPlayerAI *self)
{
    self->NoOpSlot5();
}

/* 0x50C910 (thiscall, the object as ecx, the player and the flag; ret 8): the base constructor of the three player AI classes.
   The original's EH frame is cleanup-only (no catch) and is not reproduced. The sub-objects are placed where the constructor
   stores them: the task forces at +0x84, +0xD4, +0x124, +0x174, +0x1C4 and the squad at +0x23C (their members are at the
   offsets of the destructor, not the kPart values used by Load and Save). The callers ignore eax. */
void CAIPlayerAI::ConstructBase(void *object, int32_t player, uint32_t flag)
{
    CAIPlayerAI *const self = static_cast<CAIPlayerAI *>(object);
    char *const base = reinterpret_cast<char *>(object);

    /* the temporary vtables of the base body; the last two stores below are the final ones */
    self->vptr = 0x005F6114u;
    self->secondaryVptr = 0x005CC820u;
    self->darkTribeFlag = static_cast<uint8_t>(flag);
    self->playerIndex = static_cast<uint32_t>(player);

    /* the race, and the two lists of the race (the tables are arrays indexed by the race, not pointers) */
    const int32_t race = S4R_CPlayerManager_Race(static_cast<uint32_t>(player));
    self->race = static_cast<uint32_t>(race);
    self->valueList14 = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(reinterpret_cast<const uint32_t *>(0x0065F188u)[race]));
    self->valueList18 = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(reinterpret_cast<const uint32_t *>(0x0065F1B4u)[race]));

    /* the scheduler at +0x1C */
    game::ai::agents::CAIScheduler *const scheduler =
        reinterpret_cast<game::ai::agents::CAIScheduler *>(base + kDtorScheduler);
    ::new (static_cast<void *>(scheduler)) game::ai::agents::CAIScheduler();

    /* the list count and the eight dwords from +0x4C are cleared */
    self->listCount = 0;
    uint32_t *const cleared = reinterpret_cast<uint32_t *>(base + 0x4C);
    for (uint32_t i = 0; i < 8u; ++i)
        cleared[i] = 0;

    /* the event queue at +0x6C */
    reinterpret_cast<game::ai::CAIEventQueue *>(base + 0x6C)->Construct();

    /* five reservoir task forces: a placement new of CAITaskForceReservoir (its vptr, 0x5F6958 in the original), then
       CAITaskForce::Construct (player, list 1, subtype 1, 0x80000000) */
    static const uint32_t kTaskForceOffsets[5] = { 0x84u, 0xD4u, 0x124u, 0x174u, 0x1C4u };
    for (uint32_t offset : kTaskForceOffsets) {
        game::ai::taskforce::CAITaskForce *const taskForce = ::new (static_cast<void *>(base + offset))
            game::ai::taskforce::CAITaskForceReservoir();
        taskForce->Construct(static_cast<uint32_t>(player), 1u, 1, 0x80000000u);
    }

    /* the global suicide mission agent at +0x214: built by its constructor with the name (the owner is zeroed there) */
    game::ai::agents::CAIAgentGlobalSuicideMission *const suicide =
        ::new (static_cast<void *>(base + 0x214)) game::ai::agents::CAIAgentGlobalSuicideMission("global suicide");

    /* the squad task force of the suicide target at +0x23C: a placement new of CAITaskForceSquad (its vptr), then
       CAITaskForceSquad::Construct (player, subtype 4, flags 0) */
    game::ai::taskforce::CAITaskForceSquad *const suicideSquad = ::new (static_cast<void *>(base + 0x23C))
        game::ai::taskforce::CAITaskForceSquad();
    suicideSquad->Construct(static_cast<uint32_t>(player), 4, 0u);

    /* the final vtables of the base body, then the owner of the agent is this object */
    self->vptr = 0x005F6930u;
    self->secondaryVptr = 0x005F6924u;
    suicide->SetOwner(self);

    /* the scheduler starts with the agent as its node and the values 0x96, 0x100 and 8 */
    scheduler->Init(static_cast<game::ai::agents::CAIAgent *>(suicide), 0x96u, 0x100u, 8u);
}

/* 0x50C910: thunk to CAIPlayerAI::ConstructBase (thiscall, two stack arguments, ret 8; returns the object) */
void *CC_THISCALL S4R_CAIPlayerAI_ConstructBase(void *object, int32_t player, uint32_t flag)
{
    game::ai::players::CAIPlayerAI::ConstructBase(object, player, flag);
    S4R_NO_TAIL_JUMP();
    return object;
}

/* 0x50C740 (cdecl, two stack arguments: the player and the load stream or 0; ret 0; eax = the object): Create. The race of the
   player (S4R_CPlayerManager_Race) is 3 for a dark tribe player. The first node of the pool at CAIPlayerAI::ReleaseHead() is taken (the
   next index at its +4 becomes the head; the new head's field a is set to -1). The object is constructed when the pool gave one.
   Then the primary vtable slot 2 runs thiscall with no argument (stream 0), or the secondary vtable (object + 4) slot 0 runs
   stdcall with the object's secondary base and the stream. Bug of the original kept: an empty pool gives a null object, and the
   vtable reads on it crash. The original's exception frame is cleanup-only and is not reproduced. */
void *CAIPlayerAI::Create(int32_t player, io::stream::CMemStream *arg)
{
    const int32_t race = S4R_CPlayerManager_Race(static_cast<uint32_t>(player));

    char *object = nullptr;
    const int32_t head = CAIPlayerAI::ReleaseHead();
    if (head >= 0) {
        const int32_t next = CAIPlayerAI::PoolNext(head);
        CAIPlayerAI::ReleaseHead() = next;
        if (next >= 0) {
            CAIPlayerAI::PoolPrev(next) = -1;
        }
        object = static_cast<char *>(CAIPlayerAI::PoolObject(head));
    }

    void *result = nullptr;
    if (object != nullptr) {
        result = (game::IsRace(race, game::RaceKind::DarkTribe)) ? game::ai::players::CAIDarkTribePlayerAI::Construct(object, player)
                             : game::ai::players::CAINormalPlayerAI::Construct(object, player);
    }

    /* the vtable reads of the original: a null result faults here, as it does there */
    void **primary = *reinterpret_cast<void ***>(result);
    if (arg == nullptr) {
        ((void (CC_THISCALL *)(void *))primary[2])(result);
    } else {
        void *secondary = static_cast<char *>(result) + 4;
        void **secondaryVtable = *reinterpret_cast<void ***>(secondary);
        ((void (CC_STDCALL *)(void *, io::stream::CMemStream *))secondaryVtable[0])(secondary, arg);
    }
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
    CAIPlayerAI::Release(player);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x50C4C0: thunk to CAIPlayerAI::InitPool (cdecl, no arguments, ret 0) */
void CC_CDECL S4R_CAIPlayerAI_InitPool(void)
{
    CAIPlayerAI::InitPool();
}

/* 0x50D520: thunk to CAIPlayerAI::Load */
void CC_STDCALL S4R_CAIPlayerAI_Load(CAIPlayerAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x50D5E0: thunk to CAIPlayerAI::Save */
void CC_STDCALL S4R_CAIPlayerAI_Save(CAIPlayerAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x50CBA0: thunk to CAIPlayerAI::DtorBody (thiscall, no arguments, ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_DtorBody(CAIPlayerAI *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}
