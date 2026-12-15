/**
 * @file CAIAgentPioneers.cpp
 * @brief CAIAgentPioneers (namespace game::ai): the deleting destructor (0x505F40), its body (0x505F60) and the tick (0x5061A0).
 */

/*
 * CAIAgentPioneers.cpp - the pioneer agent (CAIAgentPioneers.hpp). Rebuilt: the deleting destructor, the body and the tick.
 *
 * The tick (slot 1, 0x5061A0, ret 8), in order:
 *   1. The owner's player index p (owner+4, its +0xC) selects the player record P (AIPlayerRecord(p)). When P+0x48 is 0 or
 *      less, the tick returns (this+8 << 14) | 1 at once.
 *   2. Pass 1 over the owner's list at owner+0x3C (nodes: id word at +0, next at +0x10). The next node is read before the
 *      calls. For each node of kind 0x2F: 0x514910 (on the list) and 0x514870 (on the candidate list, arg 2).
 *   3. The candidate list at owner+0xA54 (count at +0xC, head at +0x10). A count of 0 or less zeroes the cache (+0x28, +0x2C,
 *      +0x30) and returns 0x80.
 *   4. The cache (+0x28 x, +0x2C y, +0x30 stamp) is kept when x > 0, y > 0, the stamp is not 0 and stamp + 0x578 is after
 *      the game time (0x7D8950). Then the neighbour walk 0x434140 (state: index 0, the cache x and y, the end word at
 *      0x66E5DE, the key owner+0x104) visits the cells around the cache: a cell whose record low word (0x9040FC) equals the
 *      key is the target when the block test passes (the block's word 0 minus the word at the team index, both in the
 *      0x820324 table, is 16 or more it is not kept). If no neighbour fits, or the cache is not valid, the cache is refreshed
 *      (refresh = 1, stamp 0): x, y from owner+0xF8 and owner+0xFC through the refresh 0x506010. When that fails, the candidate
 *      list's first node's packed position (0x5082E0, x low word, y high word) is tried in locals, and copied in on success.
 *      On success the stamp is the game time.
 *   5. Pass 2 over the candidate list: a node takes the game time as its stamp, and the object is created at the cache
 *      position (0x5085F0, flag 1). Without a refresh the node must also pass ObjectListKindIs11 (0x508940). The walk has no
 *      count limit. Returns 0.
 *
 * Boundary (kept as calls to the originals): 0x514910, 0x514870, 0x434140, 0x506010, 0x5085F0.
 * Rebuilt leaves used: game::ai::ObjectWordC, ObjectListKindIs11, ObjectPackedPosition; Landscape::Size() (the width at 0x6829A8).
 */
#include "s4.h"
#include "game/map/CellIndex.hpp"
#include "game/map/Landscape.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentPioneers.hpp"

using game::ai::agents::CAIAgentPioneers;

namespace {

/* boundary calls: the originals, with their conventions (thiscall with ecx = the object; cdecl for the create) */
#define FUN_00514910_Owner     ((uint32_t (CC_THISCALL *)(void *list, uint32_t id))0x00514910)
#define FUN_00514870_Candidate ((uint32_t (CC_THISCALL *)(void *list, uint32_t id, uint32_t arg))0x00514870)
#define FUN_00434140_Step      ((bool (CC_THISCALL *)(void *state, int32_t *x, int32_t *y))0x00434140)
#define FUN_00506010_Refresh   ((bool (CC_THISCALL *)(void *self, int32_t *x, int32_t *y))0x00506010)
#define FUN_005085F0_Create    ((void (CC_CDECL *)(uint32_t id, int32_t x, int32_t y, uint32_t flag))0x005085F0)

/* the state of the neighbour walk 0x434140 (the object is its ecx): the next neighbour index, the base x and y, the end index
   (the word at 0x66E5DE) and the owner's key (owner+0x104) */
struct NeighbourWalk {
    int32_t  index;   /* +0 */
    int32_t  baseX;   /* +4 */
    int32_t  baseY;   /* +8 */
    int32_t  end;     /* +0xC */
    uint32_t key;     /* +0x10 */
};
static_assert(sizeof(NeighbourWalk) == 0x14, "NeighbourWalk layout");

/* the end index of the neighbour walk: the word at 0x66E5DE (zero-extended) */
int32_t NeighbourEnd()
{
    return static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(0x0066E5DE));
}

/* the owner's fields (read by offset, as the other agents of the family do) */
uint8_t *Ptr(uint8_t *base, uint32_t offset)
{
    return *reinterpret_cast<uint8_t **>(base + offset);
}

uint32_t Dword(const uint8_t *base, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(base + offset);
}

/* the cell's record: the word of the cell at 0x681DFC (a pointer to one word per cell: the record index), then the low word of
   the 20-byte record at 0x9040FC (its dword at +0) */
uint32_t CellRecordLow(game::map::CellIndex cell)
{
    const uint16_t *recordIds = GAME_VAR(uint16_t *, 0x00681DFC);
    const uint32_t record = recordIds[cell];
    return *reinterpret_cast<const uint32_t *>(0x009040FC + 20 * record) & 0xFFFF;
}

/* the word of the influence table (0x820324, nine words per block of 16 by 16 cells, block = (y >> 4) * 64 + (x >> 4)) */
uint32_t BlockWord(uint32_t index)
{
    return reinterpret_cast<const uint16_t *>(0x00820324)[index];
}

/* the block index of a cell position (signed shifts, as the original's sar) */
uint32_t BlockOf(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(((y >> 4) << 6) + (x >> 4));
}

/* the player index of the owner (owner+4 is the player object, its +0xC the index) */
uint32_t PlayerOf(uint8_t *owner)
{
    return AIOwnerPlayerIndex(owner);
}

} /* namespace */

namespace game::ai::agents {
/* 0x505F60 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentPioneers::DtorBody()
{
    CAIAgent::DtorBody();
}

/* 0x505F40 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentPioneers *CAIAgentPioneers::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x5061A0 (ret 8): slot 1, the tick. See the file comment for the steps. */
uint32_t CAIAgentPioneers::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    uint8_t *owner = reinterpret_cast<uint8_t *>(this->owner);
    const uint32_t player = PlayerOf(owner);

    /* step 1: the player record's count (P+0x48) */
    uint8_t *record = AIPlayerRecord(player);
    if (static_cast<int32_t>(Dword(record, 0x48)) <= 0)
        return (this->reserved08[0] << 14) | 1;

    /* step 2: pass 1 over the owner's list (kind 0x2F) */
    uint8_t *list = Ptr(owner, 0x3C);
    uint8_t *candidates = owner + 0xA54;
    for (uint8_t *node = Ptr(list, 0x10); node != nullptr;) {
        uint8_t *next = Ptr(node, 0x10); /* read before the calls, as the original does: a call may unlink the node */
        uint32_t id = *reinterpret_cast<uint16_t *>(node);
        if (game::ai::ObjectWordC(id) == 0x2F) {
            FUN_00514910_Owner(list, id);
            FUN_00514870_Candidate(candidates, id, 2);
        }
        node = next;
    }

    /* step 3: an empty candidate list zeroes the cache and returns 0x80 */
    if (static_cast<int32_t>(Dword(candidates, 0xC)) <= 0) {
        this->cacheX = 0;
        this->cacheY = 0;
        this->cacheStamp = 0;
        return 0x80;
    }

    const uint32_t time = AI_GAME_TICK;

    /* step 4: the cache, the neighbour walk, or the refresh */
    bool refreshed = false;
    bool keepCache = false;
    const bool cacheValid = this->cacheX > 0 && this->cacheY > 0 && this->cacheStamp != 0 &&
                            this->cacheStamp + 0x578 > time;
    if (cacheValid) {
        NeighbourWalk walk = {};
        walk.index = 0;
        walk.baseX = this->cacheX;
        walk.baseY = this->cacheY;
        walk.end = NeighbourEnd();
        walk.key = Dword(owner, 0x104);

        const uint32_t stride = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        for (;;) {
            const game::map::CellIndex cell = game::map::GridIndex(static_cast<uint32_t>(this->cacheX), static_cast<uint32_t>(this->cacheY), stride);
            if (CellRecordLow(cell) == walk.key) {
                /* the block test: the block's word 0 minus the word at the team index of the player */
                const uint32_t team = AI_PLAYER_TEAM_TABLE[player];
                const uint32_t block = BlockOf(this->cacheX, this->cacheY) * 9;
                const int32_t difference = static_cast<int32_t>(BlockWord(block)) -
                                           static_cast<int32_t>(BlockWord(team + block));
                if (difference >= 0x10) {
                    keepCache = false; /* a height difference of 16 or more: refresh */
                } else {
                    keepCache = true;
                }
                break;
            }
            if (!FUN_00434140_Step(&walk, &this->cacheX, &this->cacheY))
                break;
        }
    }

    if (!keepCache) {
        /* the refresh: the owner's position, through 0x506010 */
        refreshed = true;
        this->cacheStamp = 0;
        this->cacheX = static_cast<int32_t>(Dword(owner, 0xF8));
        this->cacheY = static_cast<int32_t>(Dword(owner, 0xFC));
        if (FUN_00506010_Refresh(this, &this->cacheX, &this->cacheY)) {
            this->cacheStamp = time;
        } else {
            /* the fallback: the first candidate's packed position, in locals */
            uint8_t *head = Ptr(candidates, 0x10);
            if (head != nullptr) {
                const uint32_t id = *reinterpret_cast<uint16_t *>(head);
                const uint32_t packed = game::ai::ObjectPackedPosition(id);
                int32_t x = static_cast<int32_t>(packed & 0xFFFF);
                int32_t y = static_cast<int32_t>(packed) >> 16;
                if (FUN_00506010_Refresh(this, &x, &y)) {
                    this->cacheX = x;
                    this->cacheY = y;
                    this->cacheStamp = time;
                }
            }
        }
    }

    /* step 5: pass 2 over the candidates */
    for (uint8_t *node = Ptr(candidates, 0x10); node != nullptr;) {
        const uint32_t id = *reinterpret_cast<uint16_t *>(node);
        bool take = true;
        if (!refreshed && game::ai::ObjectListKindIs11(id) == 0)
            take = false;
        if (take) {
            *reinterpret_cast<uint32_t *>(node + 4) = time;
            FUN_005085F0_Create(id, this->cacheX, this->cacheY, 1);
        }
        node = Ptr(node, 0x10);
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIAgentPioneers_DtorBody(CAIAgentPioneers *self) { self->DtorBody(); }
CAIAgentPioneers *CC_THISCALL S4R_CAIAgentPioneers_DeletingDtor(CAIAgentPioneers *self, uint32_t flags) { return self->DeletingDtor(flags); }
uint32_t CC_THISCALL S4R_CAIAgentPioneers_Tick(CAIAgentPioneers *self, uint32_t arg1, uint32_t arg2) { return self->Tick(arg1, arg2); }
