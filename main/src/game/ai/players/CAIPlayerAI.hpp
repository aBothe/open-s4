/* game/ai/CAIPlayerAI.hpp - CAIPlayerAI (vtable 0x5F6924; the RTTI name "CAIPlayerAI" is in the exe): the AI of one player.
   It is made of eight embedded sub-objects (each starts with its own vtable pointer) at +0x68, +0x80, +0xD0, +0x120, +0x170,
   +0x1C0, +0x210 and +0x238; their fields are not known yet and stay in their own classes. Rebuilt: Load (slot 0, 0x50D520)
   and Save (slot 1, 0x50D5E0), both stdcall with the object and the stream (ret 8). Load reads the stream's tags 0xA5910000,
   0xA5910002 and 0xA5910001 around the sub-objects, reads a version (1 or 2) and loads the last three sub-objects only when
   the version is 2 or more. Save writes the same tags, the version 2 and all eight sub-objects. The sub-objects' own
   Load and Save are still the original code. Namespace game::ai. */
#ifndef S4R_CAIPLAYERAI_HPP
#define S4R_CAIPLAYERAI_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/CAIEventQueue.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::players {
class CAIPlayerAI {
public:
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
    static int32_t &PoolPrev(int32_t index) { return *reinterpret_cast<int32_t *>(PoolAddress(index)); }
    static int32_t &PoolNext(int32_t index) { return *reinterpret_cast<int32_t *>(PoolAddress(index) + 4u); }
    /* 0x50C4C0 (cdecl, no arguments; ret 0): InitPool (the name is a guess). Builds the free list of the nodes (692 bytes each, from
     * 0x7D9074; the head at 0x7D9070 is 0): node 0 has field a -1 and next 1; nodes 1 to 7 have a = n - 1 and next = n + 1 (+0 and +4);
     * node 8, the last one, has a = 7 (0x7DA614) and next = -1 (0x7DA618). */
    static void InitPool();
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x50D520 (slot 0), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x50D5E0 (slot 1), ret 8 */
    /* slot 4 (0x50D4C0, stdcall: the object is the first stack argument, ret 4). The base tick of the player: three helpers on
     * this (0x50CF40, 0x50D0D0, 0x50D470), slot 1 of the embedded object at kTickPart with (the game tick, 0x1FF), then slot 1
     * of each pointer of the list (kListCount dwords count, the pointers from kListItems), each called with the element as its
     * stdcall argument. */
    void Tick();
    /* 0x50C520 (thiscall, four stack arguments: type, a, b, c; ret 0x10): the player's event. Appends the item {type, a, b, c} to
     * eventItems: with room for one item the item goes to the end; else the storage is replaced by a block of (count + max(count, 1))
     * items with the old items copied first and the new item after them, and the old block is freed. Called by CAIMain. */
    void Event(int32_t type, int32_t a, int32_t b, int32_t c);
    /* slot 5 (0x50D510, thiscall, ret 0): a no-op. */
    void NoOpSlot5();
    /* 0x50CF40 (thiscall, no arguments; ret 0): the element of the items list (count at kListCount, read once; signed) gets 0x510430
     * (thiscall, no arguments; the thunk to 0x510740) with the element as its this, in list order. */
    void StepItems();
    /* 0x50D470 (thiscall, no arguments; ret 0): for each node of the list at nodeHead: its id (the word at +0, zero-extended) and its
     * next node (+0x10, read before the calls) are taken; 0x508520 (cdecl: the id, the kind nibble and the low word of the id's entry)
     * gives the kind and the word, then 0x50CF60 (thiscall on this, the id, the kind, the word; ret 0xC) runs. */
    void ApplyNodes();
    /* 0x50CF60 (thiscall, three stack arguments: id, kind, word; ret 0xC): the items of the list (count at kListCount, read once,
     * signed; items from kListItems, each a CAISectorAI) are scanned in order; the first one whose sectorNumber (+0x104) equals word
     * gets NotifyItem(id, kind), then the scan ends. Nothing runs when no item matches. */
    void NotifySector(uint32_t id, uint32_t kind, uint32_t word);
    /* 0x50D010 (thiscall, one stack argument: the sector number; ret 4; result in al): true when an item of the list (count at
     * kListCount, signed; items from kListItems) has its sectorNumber (+0x104) equal to the argument. Guess of the name: a lookup. */
    bool ContainsSectorNumber(uint32_t number);
    /* 0x50D380 (thiscall, no arguments; ret 0; returns the count in eax): AddFreeObjectsToSlotList. For each value of the list at
     * +0x14 (up to the zero), the objects of the first list of the player's value (0x508F00 then 0x508F40 for the next) are
     * passed to AddWhenFree; then the same for the list at +0x18 (0x508E50 and 0x508EA0). AddWhenFree adds the id to the task
     * force at +0x84 (CAITaskForce::AddCandidate, 0x514870, mode 0) when its holder record is null or its dword at +8 is 0.
     * Returns the number of ids of the first pass plus those of the second. The callers ignore the result. */
    int32_t AddFreeObjectsToSlotList();
    /* slot 3 (0x50C890, shared by the three player AI classes, stdcall with the object, ret 4). Runs DtorBody on the object,
     * then pushes the object's index onto the free list headed at 0x7D9070 (nodes of 692 bytes from 0x7D9074: field a at +0
     * (set to -1), the old head at +4). The head is set to the index. Static: the object is a stack argument. */
    static void Release(CAIPlayerAI *player);
    /* 0x50C740 (cdecl, two stack arguments: the player and the load stream or 0; ret 0; returns the object in eax): Create.
     * Takes the first node of the free pool (CAIPlayerAI::ReleaseHead(); nodes of 692 bytes from 0x7D9074, the next index at +4), then
     * constructs a dark tribe player when the player's race is 3 (CAIDarkTribePlayerAI::Construct), else a normal one
     * (CAINormalPlayerAI::Construct). The object's primary vtable slot 2 runs thiscall with no argument when the stream is 0;
     * otherwise the secondary vtable (object + 4) slot 0 (Load) runs stdcall with the stream. Returns the object. When the pool is
     * empty the original dereferences a null object (the crash is kept). The original's exception frame is cleanup-only and is not reproduced. */
    static void *Create(int32_t player, io::stream::CMemStream *arg);
    /* 0x50C910 (thiscall, two stack arguments: the player and the flag byte; ret 8; returns the object): the base constructor of the
     * three player AI classes, rebuilt here (CAIPlayerAI.cpp). The derived constructors call it with their flag (1 for the dark
     * tribe, 0 for the normal player) and then set their own vtables. Static: the object is an argument. The EH frame of the original
     * is cleanup-only and is not reproduced. */
    static void ConstructBase(void *object, int32_t player, uint32_t flag);
    /* 0x50CBA0 (thiscall, no arguments; ret 0; hooked as S4R_CAIPlayerAI_DtorBody): the non-deleting destructor body of the class.
     * Sets the vptrs 0x5F6930 (+0) and 0x5F6924 (+4), destroys the sub-objects at +0x23C, +0x214 (through 0x5030F0), +0x1C4, +0x174,
     * +0x124, +0xD4 and +0x84 (through 0x514720), frees the pointer at +0x78 (game_delete), clears +0x78..+0x80, calls slot 0 of each
     * list item (stdcall), clears the list, then the scheduler destructor body 0x5031F0 on +0x1C. Its exception frame is reproduced:
     * the nine-state unwind map at 0x618270 is UnwindDtorBodyFrom (a guard in DtorBody runs it). */
    void DtorBody();
    /* the unwind actions of the destructor's frame (0x618270): from the state down to 0, state k destroys the member of state k-1
     * (0x5BA777 +0x214, 0x5BA769 +0x1C4, 0x5BA75B +0x174, 0x5BA74D +0x124, 0x5BA73F +0xD4, 0x5BA731 +0x84, 0x5BA726 the event items
     * (0x507B70), 0x5BA71B the list (0x50D6A0), 0x5BA710 the scheduler +0x1C); the state -1 stops the walk. */
    void UnwindDtorBodyFrom(int32_t state);
    /* the state-2 region of DtorBody and the unwind action of state 2 (0x507B70): game_delete on the event items' block, then first,
     * last and end are zeroed. */
    void FreeEventItems();
    /* the list loop of DtorBody and the unwind action of state 1 (0x50D6A0): each item's slot 0 (stdcall, the item as argument), its
     * slot zeroed, the count read on every pass, then the count is zeroed. */
    void ReleaseListItems();
    /* the sub-object and pointer offsets the destructor uses (checked against the disassembly of 0x50CBA0) */
    enum : uint32_t {
        kDtorPart23C = 0x23C,
        kDtorPart214 = 0x214,
        kDtorPart1C4 = 0x1C4,
        kDtorPart174 = 0x174,
        kDtorPart124 = 0x124,
        kDtorPartD4 = 0xD4,
        kDtorPart84 = 0x84,
        kDtorPtr78 = 0x78,
        kDtorScheduler = 0x1C
    };

    /* the offsets of the tick: the embedded object whose slot 1 is the tick part, and the list of the base tick */
    enum : uint32_t {
        kTickPart = 0x01C,
        kListCount = 0x048,
        kListItems = 0x04C
    };

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer) */
    enum : uint32_t {
        kPartA = 0x068,
        kPartB = 0x080,
        kPartC = 0x0D0,
        kPartD = 0x120,
        kPartE = 0x170,
        kPartF = 0x1C0,
        kPartG = 0x210,
        kPartH = 0x238
    };

    uint32_t vptr;          /* +0x00: the vtable 0x5F6930 (the base constructor's last store; 0x5F6114 while it runs) */
    uint32_t secondaryVptr; /* +0x04: the secondary vtable 0x5F6924 (0x5CC820 while the base constructor runs) */
    uint8_t  darkTribeFlag; /* +0x08: the flag argument of the base constructor (1 for the dark tribe, 0 for the normal player) */
    uint8_t  pad09[0x0C - 0x09];
    uint32_t playerIndex;   /* +0x0C: the constructor's argument (0x50C949); indexes the per-player tables */
    uint32_t race;          /* +0x10: the player's race (CPlayerManager::Race, stored by the base constructor) */
    uint32_t *valueList14;  /* +0x14: the zero-terminated values of the first pass of AddFreeObjectsToSlotList */
    uint32_t *valueList18;  /* +0x18: the zero-terminated values of the second pass of AddFreeObjectsToSlotList */
    uint8_t  pad1C[0x48 - 0x1C];
    int32_t  listCount;     /* +0x48: the count of the list at kListItems (signed; the tick and the destructor read it) */
    uint8_t  pad4C[0x74 - 0x4C];
    /* +0x74: the player's event vector (the unused dword at +0x74, first at +0x78 (freed by the destructor), last at +0x7C and end at
     * +0x80, cleared by the destructor). The same layout as the items of CAIEventQueue. */
    CAIEventQueue::Items eventItems;
    uint8_t  pad84[0x94 - 0x84];
    uint8_t *nodeHead;      /* +0x94: the head of the node list that ApplyNodes walks (the node type is not named yet) */
    uint8_t  pad98[0x23C - 0x98];
    uint8_t  suicideTarget[0x50]; /* +0x23C: the task force of the global suicide mission agent (built by 0x516480) */

    taskforce::CAITaskForce &SuicideTarget() { return *reinterpret_cast<taskforce::CAITaskForce *>(suicideTarget); }
};
}

static_assert(offsetof(game::ai::players::CAIPlayerAI, vptr) == 0x00, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, secondaryVptr) == 0x04, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, darkTribeFlag) == 0x08, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, playerIndex) == 0x0C, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, race) == 0x10, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, valueList14) == 0x14, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, valueList18) == 0x18, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, listCount) == 0x48, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, eventItems) == 0x74, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, nodeHead) == 0x94, "CAIPlayerAI layout");
static_assert(offsetof(game::ai::players::CAIPlayerAI, suicideTarget) == 0x23C, "CAIPlayerAI layout");

/* hook entry points (the rebuilt code of CAIPlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIPlayerAI_Load(game::ai::players::CAIPlayerAI *self, io::stream::CMemStream *stream); /* 0x50D520 (slot 0) */
void CC_STDCALL S4R_CAIPlayerAI_Save(game::ai::players::CAIPlayerAI *self, io::stream::CMemStream *stream); /* 0x50D5E0 (slot 1) */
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
