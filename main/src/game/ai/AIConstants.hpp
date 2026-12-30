/**
 * @file AIConstants.hpp
 * @brief (constants)
 * @details
 *   the game addresses and layouts that the attack family's files share: the random block 0x7D894C (pointer) and the tick 0x7D8950; the player records at 0x805F50 (stride 0x17C; P[0] count, P[1] time (times 840), P[2] chance, P[3] and P[4] strengths); the team table 0x8076DC, the player mask table 0x807700 and the search mask table 0x807724 (by flags & 0xF); the kind records at 0x7D89B0 (stride 0x58); the trace ring 0x65D588.
 */

/* game/ai/AIConstants.hpp - the game addresses and layouts that the files of game/ai share (the attack family and its
   helpers). Namespace game::ai (the addresses are macros, so the namespace only holds the layout constants).
   The per-player records and tables are indexed by the player index p (CAISectorAI::PlayerIndex). */
#ifndef S4R_AICONSTANTS_HPP
#define S4R_AICONSTANTS_HPP

#include "game/ai/AIEvaluationState.hpp"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/ai/CAIPlayerSettings.hpp"
#include <stdint.h>
#include "util/CRandom.hpp"
#include "game/map/CellCoord.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/ai/AIMaskTables.hpp"

/* the AI's random generator: a pointer to it at 0x7D894C */
/* the pointer at 0x7D894C: the AI's random block (set by CAIMain) */
inline util::CRandom *&AIRandomRef() { static util::CRandom *value{}; return value; }
static inline util::CRandom &AIRandom() { return *AIRandomRef(); }

/* the per-player settings of the AI: the dword at 0x805F50 + p * 0x17C points at the row in use of the player's slot
   (CAIPlayerSettings; its fields are used by the attack family and the Dark Tribe) */
#define AI_PLAYER_TIME_FACTOR    0x348  /* 840: the factor of attackDelay */

static inline const game::ai::CAIPlayerSettings &AIPlayerSettings(uint32_t p)
{
    return *reinterpret_cast<const game::ai::CAIPlayerSettings *>(game::ai::CAIPlayerSlotTable::Instance().slots[p].current);
}

/* per-player tables, a dword per player index: the team (0x8076DC: players are allied when their teams are equal, see
   CGameRun.cpp), and the mask of the players on that team, the player itself included (0x807700; the bit of player p is
   (1 << p) >> 1). 0x5185A1 builds the masks from the teams. */
/* (the mask tables: AIMaskTables::PlayerMasks() and AIMaskTables::SearchMasks(), game/ai/AIMaskTables.hpp) */

/* the search mask table (0x807724): a dword per player index (a node's flags & 0xF), the mask of that player's enemies: the players with a team that are not in 0x807700 (built with it); the mask of the search 0x51DA40 */

/* the strength record of each kind (0x7D89B0 + k * 0x58): its first dword is the strength a kind needs. The records start
   0x38 into the evaluation table: value 14 of its entry k. */
static inline int32_t AIKindStrength(uint32_t kind)
{
    return static_cast<int32_t>(game::ai::CAIEvaluationTable::Instance().entries[kind].values[14]);
}

/* the fields of an object of the object list (CObjectList): the value at +4 (0x508230), the
   nibble of +0x20 (0x5083A0), the flags at +0x14 with 0x3000000 (0x508330), the packed position at +0x18 (0x5082E0) and
   at +0x4C (0x508AB0, whose type byte at +0xA is 8) */

/* the owner of an agent is its sector AI (game/ai/sectors/CAISectorAI.hpp and the two derived classes) */
#define AI_OWNER_LIST_INDEX      2        /* the list of the attack family in the owner's task force group */

/* the flags of the player's slot (CAIPlayerSlotTable): bit 26: a node's wait is cleared, bit 28 and 29: the recruitment's two
   counts are skipped, bit 30: the squad manager does nothing */
static inline uint32_t AIPlayerSlotFlags(uint32_t p)
{
    return game::ai::CAIPlayerSlotTable::Instance().slots[p].flagBits;
}

/* the AI generator's draw of the Dark Tribe ticks: the upper half of the new seed under the mask */
static inline uint32_t AIDrawBits(uint32_t mask)
{
    return AIRandom().Next() & mask;
}

#endif
