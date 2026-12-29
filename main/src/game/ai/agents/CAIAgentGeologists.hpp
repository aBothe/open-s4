/* game/ai/CAIAgentGeologists.hpp - CAIAgentGeologists (vtable 0x5F73CC; the RTTI names "Geologists" and "GeologistRole" are in the exe):
   the geologist agent of a player's AI, which sends its geologists to the mountain cells of the owner's territory.
   Rebuilt: the tick (slot 1, 0x505810), the record fill FillRecord (0x5055D0) and the cell step NextCell (0x505620). Not rebuilt
   yet: the constructor, the deleting destructor (slot 0, 0x512C30) and the owner-side helpers the tick calls (0x514910,
   0x514870), which are kept as calls to the originals; 0x5085F0 is game::ai::PostPlaceEvent.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTGEOLOGISTS_HPP
#define S4R_CAIAGENTGEOLOGISTS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentGeologists final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentGeologists(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    sectors::CAINormalSectorAI *owner;  /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */


    /* the functions; the hook thunks S4R_CAIAgentGeologists_* below call these */
    /* the record the cell search reads: x (the low word of a packed position), y (the high word, signed), and the two
       table values that FillRecord looks up (the original's record at 0x5055D0's out pointer) */
    struct GeoRecord {
        uint32_t x;          /* +0 */
        uint32_t y;          /* +4 */
        uint32_t endIndex;   /* +8: table 0x66E5BE at the third argument, clamped to 0x4A */
        uint32_t startIndex; /* +0xC: table 0x66E5BC at the second argument */
    };
    static_assert(sizeof(GeoRecord) == 0x10, "GeoRecord is 16 bytes");

    /* 0x5055D0 (ret 0xC): the packed position and the two indexes fill the record; the out pointer is ecx in the original */
    static void FillRecord(GeoRecord *rec, uint32_t position, uint32_t startIndex, uint32_t endIndex);

    /* 0x505620 (ret 8): the next cell of the record's table walk; the cell goes to the two outputs (both 0 when none) */
    static bool NextCell(GeoRecord *rec, uint32_t *x, uint32_t *y);

    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x505810 (slot 1, ret 8) */
};
}

/* hook entry point (the rebuilt code of CAIAgentGeologists.cpp; thiscall) */
uint32_t CC_THISCALL S4R_CAIAgentGeologists_Tick(game::ai::agents::CAIAgentGeologists *self, uint32_t now, uint32_t budget); /* 0x505810 (slot 1, ret 8) */
void CC_THISCALL S4R_CAIAgentGeologists_FillRecord(game::ai::agents::CAIAgentGeologists::GeoRecord *rec, uint32_t position, uint32_t startIndex, uint32_t endIndex); /* 0x5055D0 (ret 0xC) */
bool CC_THISCALL S4R_CAIAgentGeologists_NextCell(game::ai::agents::CAIAgentGeologists::GeoRecord *rec, uint32_t *x, uint32_t *y); /* 0x505620 (ret 8) */

static_assert(offsetof(game::ai::agents::CAIAgentGeologists, owner) == 0x24, "CAIAgentGeologists layout");

#endif
