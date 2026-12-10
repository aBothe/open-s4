/* game/ai/AIConstants.hpp - the game addresses and layouts that the files of game/ai share (the attack family and its
   helpers). Namespace game::ai (the addresses are macros, so the namespace only holds the layout constants).
   The per-player records and tables are indexed by the player index p (owner+4 -> +0xC) of the player's AI object. */
#ifndef S4R_AICONSTANTS_HPP
#define S4R_AICONSTANTS_HPP

#include "msvc6.h"
#include "util/CTraceRing.hpp"

/* the AI's random generator (the same block as in CAIAgentAttack.cpp and the other agents): a pointer at 0x7D894C to two
   dwords, the seed (+0) and the counter (+4). A draw counts up and steps the seed as seed = seed * 0x6C078965 + 1. */
#define AI_RANDOM_BLOCK     GAME_VAR(uint32_t *, 0x007D894C)
/* the game tick of the AI (0x7D8950; the tick value every agent compares its times with) */
#define AI_GAME_TICK        GAME_VAR(uint32_t, 0x007D8950)

/* the per-player records of the AI: 0x805F50 + p * 0x17C is a dword pointer to a player record P (its fields are used
   by the attack family): P[0] the count of attack objects (the attack does nothing below 1), P[1] a time limit (the
   attack waits until the tick is above P[1] * 840), P[2] the chance percentage of the kind draw (scaled by 1 << 16),
   P[3] and P[4] the strength percentages (P[3] for the mode 1 target, P[4] for the other modes). */
#define AI_PLAYER_RECORD_TABLE   0x00805F50
#define AI_PLAYER_RECORD_STRIDE  0x17C
#define AI_PLAYER_REC_COUNT      0      /* P[0] */
#define AI_PLAYER_REC_TIME       1      /* P[1] (times 840, 0x348) */
#define AI_PLAYER_REC_CHANCE     2      /* P[2] */
#define AI_PLAYER_REC_STRENGTH1  3      /* P[3] (mode 1) */
#define AI_PLAYER_REC_STRENGTH2  4      /* P[4] (other modes) */
#define AI_PLAYER_TIME_FACTOR    0x348  /* 840: the factor of P[1] */

/* per-player tables, a dword per player index: the team (0x8076DC: players are allied when their teams are equal, see
   CGameRun.cpp), the mask of the player's attack (0x807700; the bit of kind k is (1 << k) >> 1) */
#define AI_PLAYER_TEAM_TABLE     ((const uint32_t *)0x008076DC)
#define AI_PLAYER_MASK_TABLE     ((uint32_t *)0x00807700)

/* the search mask table (0x807724): a dword per node flag nibble (flags & 0xF), the mask of the search 0x51DA40 */
#define AI_SEARCH_MASK_TABLE     ((const uint32_t *)0x00807724)

/* the strength record of each kind (0x7D89B0 + k * 0x58): its first dword is the strength a kind needs */
#define AI_KIND_RECORD_TABLE     0x007D89B0
#define AI_KIND_RECORD_STRIDE    0x58

/* the object table by id (0x738A4C, a pointer per id; id 0 is none) and its fields: the value at +4 (0x508230), the
   nibble of +0x20 (0x5083A0), the flags at +0x14 with 0x3000000 (0x508330), the packed position at +0x18 (0x5082E0) and
   at +0x4C (0x508AB0, whose type byte at +0xA is 8) */
#define AI_OBJECT_TABLE          0x00738A4C

/* the sync trace ring (CTraceRing.hpp): the attack's trace lines are written into it (0x65D588) */
#define AI_TRACE_RING            GAME_VAR(util::CTraceRing *, 0x0065D588)

/* the owner's fields (the player's AI object; read by offset): its player object at +4 (its index at +0xC), the
   limit base at +0xA0 (the candidate limit of 0x503B00), the list base at +0x5C (the iterator list 2 is at +0xCC, the
   bucket table is at +0x68 of the base), the entries at +0x5B0 (the count) and +0x5C0 (12-byte entries: the id at +0,
   the value at +4), the position of the target record at +0x23C (used by the global suicide only) */
#define AI_OWNER_PLAYER          0x04
#define AI_OWNER_LIMIT_BASE      0xA0
#define AI_OWNER_LIST_BASE       0x5C
#define AI_OWNER_LIST_INDEX      2        /* the list of the attack family: the bucket 2 at base + 0x68 + 2 * 4 = owner + 0xCC */
#define AI_OWNER_ENTRY_COUNT     0x5B0
#define AI_OWNER_ENTRIES         0x5C0
#define AI_OWNER_ENTRY_SIZE      12
#define AI_OWNER_PLAYER_INDEX    0x0C     /* the index in the player object */

/* AssignAttackers (0x503B00) stays original (BUGS.md 111: its heap insert has no bound in the original's 0x1A8-byte frame).
   The rebuilt callers call it through this address; thiscall, one stack argument (ret 4), returns 1 when a node was assigned. */
#define FUN_00503B00_AssignAttackers ((uint8_t (CC_THISCALL *)(void *self, uint32_t arg))0x00503B00)

#endif
