/* game/ai/CAIAgentPioneers.hpp - CAIAgentPioneers (vtable 0x5F5D70; the RTTI name "Pioneers" is in the exe): the pioneer agent
   of a player's AI. It keeps a cached target cell (x, y and the time it was set) and sends the pioneers of the owner to a free
   cell near it: a cell of the owner's territory found by walking the neighbour table from the cache, or a refresh of the cache
   from the owner's position.
   Rebuilt: the deleting destructor (slot 0, 0x505F40), its body (0x505F60, a jump to the base body 0x5030F0) and the tick
   (slot 1, 0x5061A0). Load and Save are the base's (slots 3 and 4). The constructor is original (it stores the vtable at 0x505F21; not analysed here).
   The refresh 0x506010 is rebuilt (Refresh); it writes the fields +0x34 to +0x44 below and calls the candidate check 0x505F70 (now CandidateCheck; the
   original is thiscall on this and reads +0x34 and +0x38). The neighbour walk 0x434140, the owner's list calls 0x514910 and 0x514870 and
   the create 0x5085F0 stay original (called by address or through their rebuilt owners).
   The fields +0x24 to +0x30 are read and written by the tick; +0x08 (the base's reserved08[0]) is the value the tick returns when the
   owner's player record has no count. The object is embedded in the sector at +0xC3C with the next part at +0xC84, so it is 0x48 bytes.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTPIONEERS_HPP
#define S4R_CAIAGENTPIONEERS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentPioneers final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentPioneers(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentPioneers() override;
    sectors::CAINormalSectorAI *owner;        /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    int32_t   cacheX;       /* +0x28: the cached target cell x (kept while the stamp is recent) */
    int32_t   cacheY;       /* +0x2C: the cached target cell y */
    uint32_t  cacheStamp;   /* +0x30: the game time the cache was set; 0 when it is not set */
    /* +0x34..+0x47: the refresh's state (Refresh and the candidate check 0x505F70 share it; the tick does not read it) */
    uint32_t  scanRecordLow;    /* +0x34: the record's low word of the refresh's start cell (0 ends the refresh) */
    uint32_t  scanTeam;         /* +0x38: the team of the owner's player (the team table 0x8076DC) */
    int32_t   candidateX;       /* +0x3C: the candidate's x; the refresh succeeds when it is above 0 */
    int32_t   candidateY;       /* +0x40: the candidate's y */
    int32_t   candidateDistance;/* +0x44: the best candidate's distance (0x7FFFFFFF at the start) */

    /* the functions; the hook thunks S4R_CAIAgentPioneers_* below call these */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x5061A0 (slot 1, ret 8) */
    /* 0x506010 (thiscall, two stack arguments: the x and y pointers; ret 8; returns bool): the refresh of the cache. Takes the
       cell of (*x, *y) (the record low word must not be 0), then scans the ring of 49 block offsets around the owner's block. */
    bool Refresh(int32_t *x, int32_t *y);
    /* 0x505F70 (thiscall, two stack arguments: x, y; ret 8; returns bool): the candidate check of the refresh, for the block (x, y).
       Walks the tile chain of block (y << 6) + x (head word at 0x83DC2C + 4 * block, next id at +0x0E) for the first record whose
       sector is scanRecordLow and whose owner nibble is 0. Then d = word[9 * block] - word[9 * block + scanTeam] (0x820324, both
       zero-extended); when d is below candidateDistance (signed), d and the record's position (x low word, y high word) become the
       candidate. True for every such record, improved or not; false when the chain has none. */
    bool CandidateCheck(int32_t x, int32_t y);
};
}

static_assert(offsetof(game::ai::agents::CAIAgentPioneers, owner) == 0x24, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, cacheX) == 0x28, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, cacheY) == 0x2C, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, cacheStamp) == 0x30, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, scanRecordLow) == 0x34, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, candidateDistance) == 0x44, "CAIAgentPioneers layout");
static_assert(sizeof(game::ai::agents::CAIAgentPioneers) == 0x48, "CAIAgentPioneers layout");

/* hook entry points (the rebuilt code of CAIAgentPioneers.cpp; thiscall) */
game::ai::agents::CAIAgentPioneers *CC_THISCALL S4R_CAIAgentPioneers_DeletingDtor(game::ai::agents::CAIAgentPioneers *self, uint32_t flags); /* 0x505F40 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentPioneers_DtorBody(game::ai::agents::CAIAgentPioneers *self);                                              /* 0x505F60 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentPioneers_Tick(game::ai::agents::CAIAgentPioneers *self, uint32_t now, uint32_t budget);              /* 0x5061A0 (slot 1, ret 8) */
bool CC_THISCALL S4R_CAIAgentPioneers_Refresh(game::ai::agents::CAIAgentPioneers *self, int32_t *x, int32_t *y);                      /* 0x506010 (ret 8) */
bool CC_THISCALL S4R_CAIAgentPioneers_CandidateCheck(game::ai::agents::CAIAgentPioneers *self, int32_t x, int32_t y);               /* 0x505F70 (ret 8) */

#endif
