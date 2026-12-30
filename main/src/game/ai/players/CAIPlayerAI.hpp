/* game/ai/players/CAIPlayerAI.hpp - CAIPlayerAI (RTTI name; primary vtable 0x5F6930, secondary 0x5F6924 at +4): the AI of one
   player and the base of CAINormalPlayerAI and CAIDarkTribePlayerAI. Bases: IAIUnknown (Release, Update) at +0 and
   io::ISaveChunkObject (Load, Save) at +4. It holds a scheduler, a list of up to eight sector AIs, an event queue, five
   reservoir task forces, the global suicide mission agent and its squad. The objects live in the nodes of a static pool
   (692 bytes each), so Release runs the destructor and returns the node. The embedded sub-objects are union members: the
   constructor and the destructor build and destroy them in the original's order, not the compiler's. Namespace
   game::ai::players. */
#ifndef S4R_CAIPLAYERAI_HPP
#define S4R_CAIPLAYERAI_HPP

#include "msvc6.h"
#include "game/ai/IAIUnknown.hpp"
#include "game/ai/CAIEventQueue.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/agents/CAIAgentGlobalSuicideMission.hpp"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "io/ISaveChunkObject.hpp"

namespace game::ai::sectors {
class CAISectorAI;
}

namespace game::ai::players {
class CAIPlayerAI : public game::ai::IAIUnknown, public io::ISaveChunkObject {
public:
    /* the most sector AIs of one player */
    static constexpr int32_t kMaxSectors = 8;
    /* head of the free list of the nodes (692 bytes each, from 0x7D9074; the next index at +4), -1 when empty (global 0x7D9070) */
    static int32_t &ReleaseHead() { return Pool().releaseHead; }
    /* the pool of player objects: nodes of 692 bytes from 0x7D9074 (node index 0 at the base). The node is the object; its first
       dword is the previous link of the free list (poolPrev, -1 at the first node) and its second dword the next link (poolNext). */
    static constexpr uint32_t kPoolStride = 692u;
    /* the head of the free list, eight nodes and the two links of the node past them (0x7D9070 to 0x7DA61B) */
    struct PoolState {
        int32_t releaseHead;
        uint8_t nodes[8 * kPoolStride + 8];
    };
    static PoolState &Pool() { static PoolState state{}; return state; }
    static uintptr_t PoolBase() { return reinterpret_cast<uintptr_t>(Pool().nodes); }
    static uintptr_t PoolAddress(int32_t index) { return PoolBase() + static_cast<uintptr_t>(index) * kPoolStride; }
    static void *PoolObject(int32_t index) { return reinterpret_cast<void *>(PoolAddress(index)); }
    /* the two link dwords at the start of a node */
    struct PoolLinks {
        int32_t previous;   /* +0x00 */
        int32_t next;       /* +0x04 */
    };
    static_assert(sizeof(PoolLinks) == 8, "CAIPlayerAI::PoolLinks size");
    static int32_t &PoolPrev(int32_t index) { return static_cast<PoolLinks *>(PoolObject(index))->previous; }
    static int32_t &PoolNext(int32_t index) { return static_cast<PoolLinks *>(PoolObject(index))->next; }
    /* 0x50C4C0 (cdecl, no arguments; ret 0): InitPool (the name is a guess). Builds the free list of the nodes (692 bytes each, from
     * 0x7D9074; the head at 0x7D9070 is 0): node 0 has field a -1 and next 1; nodes 1 to 7 have a = n - 1 and next = n + 1 (+0 and +4);
     * node 8, the last one, has a = 7 (0x7DA614) and next = -1 (0x7DA618). */
    static void InitPool();
    /* 0x50C910 (thiscall, the player and the flag byte; ret 8): the base constructor. The derived constructors call it with the
     * flag 1 (dark tribe) or 0 (normal). The EH frame of the original is cleanup-only and is not reproduced. */
    CAIPlayerAI(int32_t player, uint32_t flag);
    /* 0x50CBA0 (thiscall, ret 0; not in the vtables): the destructor body. Destroys the suicide squad, the suicide agent (through
     * 0x5030F0) and the five task forces, frees the event items, releases the sectors, then destroys the scheduler. Its exception
     * frame is reproduced: the nine-state unwind map at 0x618270 is UnwindDtorBodyFrom (a guard runs it). */
    ~CAIPlayerAI() noexcept(false);

    /* primary vtable 0x5F6930, slot 0 (0x50C890, shared by the three player AI classes, stdcall, ret 4): the destructor, then
     * the node goes back to the head of the pool's free list */
    void CC_STDCALL Release() override;
    /* slot 1 (0x50D4C0, stdcall, ret 4): the tick. ResolvePosition on each sector, ProcessEvents, ApplyNodes, the scheduler's
     * tick (the game tick, 0x1FF), then Update of each sector. */
    void CC_STDCALL Update() override;
    /* slot 2 (0x50D510, thiscall, ret 0): the start of a player that was not loaded from a save; empty here. The name is a
     * guess. */
    virtual void Initialize();

    /* secondary vtable 0x5F6924 (at +4): slot 0 Load (0x50D520, ret 8), slot 1 Save (0x50D5E0, ret 8) */
    void CC_STDCALL Load(io::stream::CMemStream &stream) override;
    void CC_STDCALL Save(io::stream::CMemStream &stream) override;

    /* 0x50C520 (thiscall, four stack arguments: type, a, b, c; ret 0x10): the player's event. Appends the item {type, a, b, c} to
     * the event queue's items: with room for one item the item goes to the end; else the storage is replaced by a block of
     * (count + max(count, 1)) items with the old items copied first and the new item after them, and the old block is freed.
     * Called by CAIMain. */
    void Event(int32_t type, int32_t a, int32_t b, int32_t c);
    /* 0x50CF40 (thiscall, no arguments; ret 0): each sector (the count read once; signed) gets 0x510430 (the thunk to
     * 0x510740, ResolvePosition), in list order. */
    void StepItems();
    /* 0x50D470 (thiscall, no arguments; ret 0): for each member of the first task force: its id and its next node are read
     * before the calls; 0x508520 gives the kind nibble and the sector word of the id, then NotifySector runs. */
    void ApplyNodes();
    /* 0x50CF60 (thiscall, id, kind, word; ret 0xC): the first sector whose sectorNumber (+0x104) equals word gets
     * NotifyItem(id, kind). Nothing runs when no sector matches. */
    void NotifySector(uint32_t id, uint32_t kind, uint32_t word);
    /* 0x50D010 (thiscall; ret 4; al): true when a sector has this sectorNumber. The name is a guess. */
    bool ContainsSectorNumber(uint32_t number);
    /* 0x50D0D0 (thiscall, no arguments; ret 0): pops the events of the queue, gives the objects they name to the task forces and
     * passes each event on to the sectors (their Slot7, four dwords) it is for. The name is a guess. (In
     * CAIDarkTribePlayerAI.cpp, as are the next two.) */
    void ProcessEvents();
    /* 0x50CFB0 (thiscall, x, y, flag; ret 0xC): for each member of taskForce124: 5085F0(id, x, y, 1); when the flag's low byte
     * is set, 5088A0(id); then the member is removed from the task force. The name is a guess. */
    void NotifyCellItems(uint32_t x, uint32_t y, uint8_t flag);
    /* 0x50D050 (thiscall, no arguments; ret 0): for each member of taskForce1C4: 508520(id, &kind, &sector); when a sector has
     * that number, NotifySector; otherwise the member goes to the suicide squad. The name is a guess. */
    void DispatchListNodes();
    /* 0x50D380 (thiscall, no arguments; ret 0; returns the count in eax): AddFreeObjectsToSlotList. For each value of the list
     * valueList14 (up to the zero), the objects of the first list of the player's value (0x508F00 then 0x508F40 for the next) are
     * passed to AddWhenFree; then the same for valueList18 (0x508E50 and 0x508EA0). AddWhenFree adds the id to taskForce84
     * (CAITaskForce::AddCandidate, 0x514870, mode 0) when its holder record is null or its dword at +8 is 0. Returns the number
     * of ids of both passes. The callers ignore the result. */
    int32_t AddFreeObjectsToSlotList();
    /* 0x50C740 (cdecl, the player and the load stream or 0; ret 0; eax): Create. Takes the first node of the free pool, then
     * constructs a dark tribe player when the player's race is 3, else a normal one. Initialize() runs when the stream is 0,
     * else Load. When the pool is empty the original dereferences a null object (the crash is kept). The original's exception
     * frame is cleanup-only and is not reproduced. */
    static CAIPlayerAI *Create(int32_t player, io::stream::CMemStream *arg);

    taskforce::CAITaskForce &SuicideTarget() { return suicideSquad; }

    uint8_t  darkTribeFlag; /* +0x08: the flag argument of the constructor (1 for the dark tribe, 0 for the normal player) */
    uint8_t  pad09[0x0C - 0x09];
    uint32_t playerIndex;   /* +0x0C: the player of this AI; indexes the per-player tables */
    uint32_t race;          /* +0x10: the player's race (CPlayerManager::Race) */
    uint32_t *valueList14;  /* +0x14: the zero-terminated values of the first pass of AddFreeObjectsToSlotList */
    uint32_t *valueList18;  /* +0x18: the zero-terminated values of the second pass */
    union { agents::CAIScheduler scheduler; };                  /* +0x1C */
    int32_t listCount;                                          /* +0x48: the number of sectors (signed) */
    sectors::CAISectorAI *sectorList[kMaxSectors];              /* +0x4C */
    union { game::ai::CAIEventQueue events; };                  /* +0x6C: the player's events */
    union { taskforce::CAITaskForceReservoir taskForce84; };    /* +0x84: the free objects */
    union { taskforce::CAITaskForceReservoir taskForceD4; };    /* +0xD4 */
    union { taskforce::CAITaskForceReservoir taskForce124; };   /* +0x124 */
    union { taskforce::CAITaskForceReservoir taskForce174; };   /* +0x174 */
    union { taskforce::CAITaskForceReservoir taskForce1C4; };   /* +0x1C4 */
    union { agents::CAIAgentGlobalSuicideMission suicideAgent; }; /* +0x214: the global suicide mission agent */
    union { taskforce::CAITaskForceSquad suicideSquad; };       /* +0x23C: the agent's target squad */

private:
    /* the unwind actions of the destructor's frame (0x618270): from the state down to 0; the state -1 stops the walk */
    void UnwindDtorBodyFrom(int32_t state);
    /* the state-2 region of the destructor and its unwind action (0x507B70): frees the event items and zeroes the vector */
    void FreeEventItems();
    /* the sector loop of the destructor and the unwind action of state 1 (0x50D6A0): each sector's Release, its slot zeroed, the
     * count read on every pass, then the count is zeroed */
    void ReleaseListItems();
};
}

/* CAIPlayerAI is polymorphic, so offsetof is used on purpose here */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::players::CAIPlayerAI, darkTribeFlag) == 0x08, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, playerIndex) == 0x0C, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, race) == 0x10, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, valueList14) == 0x14, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, valueList18) == 0x18, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, scheduler) == 0x1C, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, listCount) == 0x48, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, sectorList) == 0x4C, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, events) == 0x6C, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, taskForce84) == 0x84, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, taskForceD4) == 0xD4, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, taskForce124) == 0x124, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, taskForce174) == 0x174, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, taskForce1C4) == 0x1C4, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, suicideAgent) == 0x214, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, suicideSquad) == 0x23C, "CAIPlayerAI layout");
#pragma clang diagnostic pop
static_assert(sizeof(game::ai::players::CAIPlayerAI) == 0x2AC, "CAIPlayerAI size");

/* hook entry points (the rebuilt code of CAIPlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIPlayerAI_Load(io::ISaveChunkObject *self, io::stream::CMemStream *stream); /* 0x50D520 (slot 0) */
void CC_STDCALL S4R_CAIPlayerAI_Save(io::ISaveChunkObject *self, io::stream::CMemStream *stream); /* 0x50D5E0 (slot 1) */
void CC_STDCALL S4R_CAIPlayerAI_Tick(game::ai::players::CAIPlayerAI *self);                                  /* 0x50D4C0 (slot 4, ret 4) */
void CC_THISCALL S4R_CAIPlayerAI_NoOpSlot5(game::ai::players::CAIPlayerAI *self);                             /* 0x50D510 (slot 5, ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_Event(game::ai::players::CAIPlayerAI *self, int32_t type, int32_t a, int32_t b, int32_t c); /* 0x50C520 (ret 0x10) */
void CC_STDCALL S4R_CAIPlayerAI_Release(game::ai::players::CAIPlayerAI *player);                             /* 0x50C890 (slot 3, ret 4) */
void CC_CDECL S4R_CAIPlayerAI_InitPool(void);                                                                /* 0x50C4C0 (cdecl, ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_StepItems(game::ai::players::CAIPlayerAI *self);                            /* 0x50CF40 (ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_ApplyNodes(game::ai::players::CAIPlayerAI *self);                           /* 0x50D470 (ret 0) */
void CC_THISCALL S4R_CAIPlayerAI_NotifySector(game::ai::players::CAIPlayerAI *self, uint32_t id, uint32_t kind, uint32_t word); /* 0x50CF60 (ret 0xC) */
bool CC_THISCALL S4R_CAIPlayerAI_ContainsSectorNumber(game::ai::players::CAIPlayerAI *self, uint32_t number); /* 0x50D010 (ret 4) */
int32_t CC_THISCALL S4R_CAIPlayerAI_AddFreeObjectsToSlotList(game::ai::players::CAIPlayerAI *self); /* 0x50D380 (ret 0) */
void *CC_CDECL S4R_CAIPlayerAI_Create(int32_t player, io::stream::CMemStream *arg);                  /* 0x50C740 (cdecl, ret 0; eax) */
void *CC_THISCALL S4R_CAIPlayerAI_ConstructBase(void *object, int32_t player, uint32_t flag);       /* 0x50C910 (thiscall, ret 8; eax = object) */
void CC_THISCALL S4R_CAIPlayerAI_DtorBody(game::ai::players::CAIPlayerAI *self);                     /* 0x50CBA0 (thiscall, ret 0) */

#endif
