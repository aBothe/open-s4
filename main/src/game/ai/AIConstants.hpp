/**
 * @file AIConstants.hpp
 * @brief (constants)
 * @details
 *   the game addresses and layouts that the attack family's files share: the random block 0x7D894C (pointer) and the tick 0x7D8950; the player records at 0x805F50 (stride 0x17C; P[0] count, P[1] time (times 840), P[2] chance, P[3] and P[4] strengths); the team table 0x8076DC, the player mask table 0x807700 and the search mask table 0x807724 (by flags & 0xF); the kind records at 0x7D89B0 (stride 0x58); the trace ring 0x65D588; the owner's offsets (player object +4, limit base +0xA0, list base +0x5C, entries +0x5B0 and +0x5C0, list head +0xCC).
 */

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

/* the owner-side calls of the squad and the Dark Tribe agents (the original's functions, kept as calls; the arguments and
   results are the original's). The owner is the player's AI object; p is the player index (owner+4 -> +0xC). */
#define FUN_00510710_Set        ((void (CC_THISCALL *)(void *owner, uint32_t arg))0x00510710)           /* ret 4 */
#define FUN_00514870_Set        ((void (CC_THISCALL *)(void *obj, uint32_t id, uint32_t zero))0x00514870) /* ret 8 */
#define FUN_00514970_Link       ((void (CC_THISCALL *)(void *node, void *head))0x00514970)               /* ret 4 */
#define FUN_00514CD0_Bucket     ((void *(CC_THISCALL *)(void *base, uint32_t bucket))0x00514CD0)         /* ret 4 */
#define FUN_005082E0_Position   ((uint32_t (CC_CDECL *)(uint32_t id))0x005082E0)                        /* ret 0 */
#define FUN_005080A0_Distance   ((int32_t (CC_CDECL *)(int32_t x, int32_t y))0x005080A0)                /* ret 0 */
#define FUN_00509690_Count      ((uint32_t (CC_CDECL *)(uint32_t p))0x00509690)                          /* ret 0 */
#define FUN_00508EE0_Count      ((uint32_t (CC_CDECL *)(uint32_t p, uint32_t kind))0x00508EE0)           /* ret 0 */
#define FUN_00508AD0_Count      ((uint32_t (CC_CDECL *)(uint32_t p, uint32_t kind, uint32_t arg))0x00508AD0) /* ret 0 */
#define FUN_00509730_Set4       ((void (CC_CDECL *)(uint32_t p, uint32_t key, uint32_t kind, uint32_t value))0x00509730) /* ret 0 */
#define FUN_005093F0_Unpack     ((uint32_t (CC_CDECL *)(uint32_t *x, uint32_t *y, uint32_t range))0x005093F0) /* ret 0 */
#define FUN_005082F0_Valid      ((uint8_t (CC_CDECL *)(uint32_t x))0x005082F0)                           /* ret 0 */
#define FUN_00514A30_Position   ((uint8_t (CC_THISCALL *)(void *node, uint32_t *a, uint32_t *b))0x00514A30) /* ret 8 */
#define FUN_00511B50_Assign     ((uint8_t (CC_THISCALL *)(void *owner, uint32_t *a, uint32_t *b, uint32_t a3, uint32_t a4))0x00511B50) /* ret 0x10 */
#define FUN_00510D90_Assign     ((void (CC_THISCALL *)(void *owner, void *node, uint32_t pos, uint32_t kind, uint32_t value))0x00510D90) /* ret 0x10 */
#define FUN_00426040_Find       ((void *(CC_THISCALL *)(void *table, uint32_t p, uint32_t kind))0x00426040) /* ret 8 (table 0x6E4F80) */
#define FUN_00431B90_Check      ((uint8_t (CC_THISCALL *)(void *role, void *building))0x00431B90)        /* ret 4 */
#define FUN_00431C00_Other      ((void (CC_THISCALL *)(void *role, void *building))0x00431C00)           /* ret 4 */
#define FUN_00508400_Lookup     ((void *(CC_CDECL *)(void *obj, uint32_t flag))0x00508400)               /* ret 0 */
#define FUN_0050BBC0_IterInit   ((void (CC_THISCALL *)(void *iter, uint32_t p, uint32_t kind))0x0050BBC0) /* ret 8 */
#define FUN_0050BBE0_IterFirst  ((void *(CC_THISCALL *)(void *iter))0x0050BBE0)                         /* ret 0 */
#define FUN_0050BC00_IterNext   ((void *(CC_THISCALL *)(void *iter))0x0050BC00)                         /* ret 0 */
#define FUN_00508C90_Locate     ((uint8_t (CC_CDECL *)(uint32_t *x, uint32_t *y, uint32_t value, uint32_t range))0x00508C90) /* ret 0 */
#define FUN_00514760_Set        ((void (CC_THISCALL *)(void *node, uint32_t arg))0x00514760)           /* ret 4 */
#define FUN_005023F0_Original   ((uint32_t (CC_THISCALL *)(void *self, uint32_t a, uint32_t b))0x005023F0) /* ret 8: the attack's start (not rebuilt; (self, mode, flag)) */

/* the owner's node lists (the owner is the player's AI object; each is a head pointer, chained by +0x24): the shamans'
   list (0x504E10, and the attack's first check 0x501D50), the gardeners' list (0x504F40), and the list of the attack's kind
   checks (0x501D80) */
#define AI_OWNER_LIST_GARDENERS  0xDC
#define AI_OWNER_LIST_SHAMANS    0xE0
#define AI_OWNER_LIST_ATTACK_KIND 0xE4

/* the player's slot record (0x805F48 + p * 0x17C): dword +0 the count (read by 0x509690 in the Dark Tribe code), +4 the flags
   (bit 26: a node's wait is cleared, bit 28 and 29: the recruitment's two counts are skipped, bit 30: the squad manager does
   nothing), +8 a pointer to the player record P (0x805F50 + p * 0x17C, read at P+0x14, P+0x30, P+0x34, P+0x50) */
#define AI_PLAYER_SLOT_TABLE    0x00805F48
#define AI_PLAYER_SLOT_STRIDE   0x17C
static inline uint32_t AIPlayerSlotFlags(uint32_t p)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(AI_PLAYER_SLOT_TABLE + 4 + p * AI_PLAYER_SLOT_STRIDE));
}
static inline uint8_t *AIPlayerRecord(uint32_t p)
{
    return *reinterpret_cast<uint8_t **>(static_cast<uintptr_t>(AI_PLAYER_SLOT_TABLE + 8 + p * AI_PLAYER_SLOT_STRIDE));
}

/* the player index of an owner (the player's AI object): owner+4 is the player object, its +0xC the index */
static inline uint32_t AIOwnerPlayerIndex(void *owner)
{
    uint8_t *player = *reinterpret_cast<uint8_t **>(static_cast<uint8_t *>(owner) + AI_OWNER_PLAYER);
    return *reinterpret_cast<uint32_t *>(player + AI_OWNER_PLAYER_INDEX);
}


/* the AI generator's draw of the Dark Tribe ticks: the counter goes up, the seed steps (seed * 0x6C078965 + 1), and the
   result is bits 16 and up of the new seed under the mask */
static inline uint32_t AIDrawBits(uint32_t mask)
{
    uint32_t *gen = AI_RANDOM_BLOCK;
    gen[1] += 1;
    gen[0] = gen[0] * 0x6C078965u + 1;
    return (gen[0] >> 16) & mask;
}

#endif
