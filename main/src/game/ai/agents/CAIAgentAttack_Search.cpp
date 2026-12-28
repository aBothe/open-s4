/**
 * @file CAIAgentAttack_Search.cpp
 * @brief CAIAgentAttack
 * @details
 *   `src/game/ai/CAIAgentAttack_Search.cpp` (CAIAgentAttack's helpers)
 *   the target helpers: SetCounters 0x503730 (ret 8: the step at +0x2C and the strength at +0x30), StartAttack 0x503750 (ret 8: the kind's team gate (0x8076DC), the state 0 test, FindTarget (kind, mode 0) and AssignAttackers 0x503B00 (arg); then state 1 and SetKey 0x503370 on the parent), SetTarget 0x503840 (ret 4: the value 0x508230, the packed position 0x508AB0 (x low word, y high word, kept as countLo and countHi), the owner player 0x5083A0 in targetOwnerPlayer; else Reset), FindTarget 0x5038E0 (ret 8: the trace "CheckStrengthAndFindAnyTarget", Reset, the search for mode 0 or a step of 15 or more, the owner's entries at +0x5C0 (count +0x5B0: id and value, 12 bytes), the mask 0x807700 of the player (or the complement of the bit of the target player), the strength of mode above 0 scaled by P[3] (mode 1) or P[4] of the player record, the kind records 0x7D89B0, the first hit by SetTarget), CheckTarget 0x503A90 (ret 4: 0x508330 of the target, the team test, a flag gives Reset or FindTarget with targetOwnerPlayer). Owner side: the calls listed in the CAIAgentAttack row. Checked (2026-12-10, milestone 3): checkrets; in Vikings 1 with the test-only mutations, FindTarget, SetTarget and CheckTarget ran with no exception line (AssignAttackers ran too in its first port; the current one has not been reached in a test). The trace texts and the ring writes follow the original's order.
 */

/*
 * CAIAgentAttack_Search.cpp - the target helpers of CAIAgentAttack (CAIAgentAttack.hpp): SetCounters (0x503730),
 * StartAttack (0x503750), SetTarget (0x503840), FindTarget (0x5038E0) and CheckTarget (0x503A90).
 *
 * The owner side (the player's AI object at agent+0x24) is read by offset: its player object at +4 (the index at +0xC),
 * the entries of its fourth squad list (count at +0x5B0, 12-byte entries from +0x5C0: (the id at +0, the value at +4). The original functions
 * that are not rebuilt here (the boundary of the target lookups): 0x508230 (the value of an id, 0 when none), 0x508AB0
 * (the packed position of an id: x in the low word, y in the high, -1 when none), 0x5083A0 (the nibble of the id's kind),
 * 0x508330 (the id's flag check), 0x51DA40 (the search for objects near a position, see AIAgentGlobalSuicideMission),
 * AssignAttackers (0x503B00, CAIAgentAttack_Nodes.cpp)
 * and the scheduler's SetKey (0x503370, rebuilt in CAIScheduler.cpp).
 *
 * The trace lines are written into the sync ring at 0x65D588 (CTraceRing). They are the original's texts.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/agents/CAIAgentAttack.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "util/CTraceRing.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/AIMapCells.hpp"

using game::ai::agents::CAIAgentAttack;

/* the original's functions called here (cdecl unless noted; the arguments are pushed in the order of the calls) */

/* the trace texts (the original's strings, in the order of their use) */
#define AI_ATTACK_TRACE_START    ("CAIAgentAttack::CheckStrengthAndFindAnyTarget(): TargetPlayerId %u, Mode %u")  /* 'CheckStrengthAndFindAnyTarget(): TargetPlayerId %u, Mode %u' */
#define AI_ATTACK_TRACE_TARGET   ("CAIAgentAttack::CheckStrengthAndFindAnyTarget(): Attack target %u")  /* 'CheckStrengthAndFindAnyTarget(): Attack target %u' */
#define AI_ATTACK_TRACE_NONE     ("CAIAgentAttack::CheckStrengthAndFindAnyTarget(): No attack")  /* 'CheckStrengthAndFindAnyTarget(): No attack' */

/* the step counter from which FindTarget searches with a mode above 0 (0x5038E0 compares the step with 15) */
#define AI_ATTACK_STEP_MIN       15


/* the player record P of an index (see AIConstants.hpp) */
static uint32_t *SearchPlayerRecord(uint32_t p)
{
    return AIPlayerRecordSlot(p);
}

/* the strength record of a kind (0x7D89B0 + k * 0x58): its first dword is the strength the kind needs */
static int32_t SearchKindStrength(uint32_t kind)
{
    return AIKindRecordDword(kind, 0);
}

/* the bit of a kind in a mask: (1 << kind) >> 1 with an arithmetic shift (the original's sar); kind 0 gives 0 */
static int32_t SearchKindBit(uint32_t kind)
{
    return static_cast<int32_t>(1u << (kind & 0x1F)) >> 1;
}

namespace game::ai::agents {
/* 0x503730 (ret 8, thiscall, two arguments): SetCounters. The step (+0x2C) and the strength needed (+0x30) are set. */
void CAIAgentAttack::SetCounters(uint32_t step, uint32_t strength)
{
    this->step = step;
    this->strengthNeeded = strength;
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentAttack_SetCounters(CAIAgentAttack *self, uint32_t step, uint32_t strength)
{
    self->SetCounters(step, strength);
}

namespace game::ai::agents {
/* 0x503750 (ret 8, thiscall, two arguments: the kind and arg): StartAttack. The kind must be 0, or a player 1 to 8
   with a team above 0 that is not the owner's team (the team table 0x8076DC), and the state must be 0. Then FindTarget
   (the kind as the target player, mode 0) and AssignAttackers (arg) run; when both succeed the state becomes 1 and the
   agent's scheduler gets its key set to 0 (SetKey of the agent itself, when it is on a list). Returns 1 when started. */
uint8_t CAIAgentAttack::StartAttack(uint32_t kind, uint32_t arg)
{
    bool gate = (kind == 0);
    if (!gate && kind - 1 < 8) {
        int32_t kindTeam = static_cast<int32_t>(static_cast<uint32_t>(game::CPlayerManager::Team(kind)));
        if (kindTeam > 0 && static_cast<uint32_t>(kindTeam) != static_cast<uint32_t>(game::CPlayerManager::Team(this->owner->PlayerIndex())))
            gate = true;
    }
    if (gate && this->state == 0) {
        if (FindTarget(kind, 0) && AssignAttackers(arg)) {
            this->state = 1;
            if (this->parent != nullptr)
                S4R_CAIScheduler_SetKey(this->parent, this, 0);
            return 1;
        }
    }
    return 0;
}
} /* namespace game::ai::agents */

uint8_t CC_THISCALL S4R_CAIAgentAttack_StartAttack(CAIAgentAttack *self, uint32_t kind, uint32_t arg)
{
    return self->StartAttack(kind, arg);
}

namespace game::ai::agents {
/* 0x503840 (ret 4, thiscall, one argument: the id): SetTarget. The value of the id (0x508230) and its packed position
   (0x508AB0) must both be above 0; then the target player is the id, the target's value is stored in targetB, its kind
   (0x5083A0, the player that owns the target) in targetOwnerPlayer and the packed position in the count (x in the low word, y in the high word). Otherwise the target
   is reset (0x503820). Returns 1 when the target is set. */
uint8_t CAIAgentAttack::SetTarget(uint32_t id)
{
    int32_t value = static_cast<int32_t>(S4R_AIObjectTable_Dword4(static_cast<int32_t>(id)));
    int32_t packed = static_cast<int32_t>(S4R_AIObjectTable_Dword4C_508AB0(static_cast<int32_t>(id)));
    if (value < 1 || packed < 1) {
        Reset();
        return 0;
    }
    this->targetPlayer = id;
    this->targetB = static_cast<uint32_t>(value);
    this->targetOwnerPlayer = static_cast<uint8_t>(S4R_AIObjectTable_ByteNibble20(static_cast<int32_t>(id)));
    this->countLo = static_cast<uint32_t>(packed) & 0xFFFF;
    this->countHi = static_cast<uint32_t>(packed >> 16);
    return 1;
}
} /* namespace game::ai::agents */

uint8_t CC_THISCALL S4R_CAIAgentAttack_SetTarget(CAIAgentAttack *self, uint32_t id)
{
    return self->SetTarget(id);
}

namespace game::ai::agents {
/* 0x5038E0 (ret 8, thiscall, two arguments: the target player id and the mode): FindTarget (the original's trace name is
   CheckStrengthAndFindAnyTarget). The trace line gets the two arguments, the target is reset, then the search runs when
   the mode is 0 or the step is 15 or more; otherwise (and when the owner has no entries) the search does not run.
   The search walks the owner's 12-byte entries (the id and the value): an entry whose id has the value of the entry and
   whose kind's bit is not in the mask (the mask is 0x807700 of the owner's player, or the complement of the bit of the
   id when it is above 0) is a candidate. With a mode above 0 the candidate needs a strength above the kind's first
   dword (the strength is the strengthNeeded scaled by the record P[3] for mode 1 or P[4] otherwise, times 100 / P);
   the others become part of the mask. The first candidate to SetTarget is the result (trace: 'Attack target'). Returns 1
   when a target was set. */
uint8_t CAIAgentAttack::FindTarget(uint32_t targetPlayerId, uint32_t mode)
{
    util::STraceEntry *entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr) {
        entry->format = AI_ATTACK_TRACE_START;
        entry->a = targetPlayerId;
        entry->b = mode;
    }
    Reset();

    bool search = (mode == 0) || static_cast<int32_t>(this->step) >= AI_ATTACK_STEP_MIN;
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    int32_t count = static_cast<int32_t>(owner.squadLists[3].count);
    if (search && count > 0) {
        uint32_t p = owner.PlayerIndex();
        int32_t mask = static_cast<int32_t>(game::ai::AIMaskTables::PlayerMasks()[p]);
        if (static_cast<int32_t>(targetPlayerId) > 0)
            mask = ~SearchKindBit(targetPlayerId);

        int32_t strength = static_cast<int32_t>(this->strengthNeeded);
        if (static_cast<int32_t>(mode) > 0) {
            /* the strength scaled to the owner's percentage: strength * 100 / P[3] (mode 1) or P[4] (other modes) */
            int32_t divisor = static_cast<int32_t>(SearchPlayerRecord(p)[mode == 1 ? AI_PLAYER_REC_STRENGTH1 : AI_PLAYER_REC_STRENGTH2]);
            if (divisor > 0)
                strength = (strength * 100) / divisor;
        }

        for (int32_t i = 0; i < count; ++i) {
            uint8_t *slot = reinterpret_cast<uint8_t *>(&owner.squadLists[3].entry[1]) + i * sizeof(SAISquadListEntry);
            uint32_t id = *reinterpret_cast<uint32_t *>(slot);
            uint32_t want = *reinterpret_cast<uint32_t *>(slot + 4);
            if (static_cast<uint32_t>(static_cast<int32_t>(S4R_AIObjectTable_Dword4(static_cast<int32_t>(id)))) != want)
                continue;
            uint8_t kind = static_cast<uint8_t>(S4R_AIObjectTable_ByteNibble20(static_cast<int32_t>(id)));
            int32_t bit = SearchKindBit(kind);
            if (mask & bit)
                continue;
            bool candidate = true;
            if (static_cast<int32_t>(mode) > 0) {
                if (strength > SearchKindStrength(kind)) {
                    candidate = true;
                } else {
                    mask |= bit;
                    candidate = false;
                }
            }
            if (candidate && SetTarget(id)) {
                entry = util::CTraceRing::Instance().Next();
                if (entry != nullptr) {
                    entry->format = AI_ATTACK_TRACE_TARGET;
                    entry->a = id;
                }
                return 1;
            }
        }
    }

    entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr)
        entry->format = AI_ATTACK_TRACE_NONE;
    return 0;
}
} /* namespace game::ai::agents */

uint8_t CC_THISCALL S4R_CAIAgentAttack_FindTarget(CAIAgentAttack *self, uint32_t targetPlayerId, uint32_t mode)
{
    return self->FindTarget(targetPlayerId, mode);
}

namespace game::ai::agents {
/* 0x503A90 (ret 4, thiscall, one argument: the flag): CheckTarget. The target must pass the id's check (0x508330 with
   targetPlayer and targetB); then it returns 1 when the target's owner (0x5083A0) is in another team than the owner's
   (the team table 0x8076DC). Otherwise, with a flag of 0, the target is reset and the result is 0; with a flag, the
   search FindTarget (the targetOwnerPlayer as the target player, mode 0) gives the result. */
uint8_t CAIAgentAttack::CheckTarget(uint8_t flag)
{
    if (game::ai::ObjectFlag24Or25AndSerial(this->targetPlayer, this->targetB)) {
        uint32_t p = this->owner->PlayerIndex();
        uint8_t kind = static_cast<uint8_t>(S4R_AIObjectTable_ByteNibble20(static_cast<int32_t>(this->targetPlayer)));
        if (static_cast<uint32_t>(game::CPlayerManager::Team(p)) != static_cast<uint32_t>(game::CPlayerManager::Team(kind)))
            return 1;
    }
    if (flag == 0) {
        Reset();
        return 0;
    }
    return FindTarget(this->targetOwnerPlayer, 0);
}
} /* namespace game::ai::agents */

uint8_t CC_THISCALL S4R_CAIAgentAttack_CheckTarget(CAIAgentAttack *self, uint8_t flag)
{
    return self->CheckTarget(flag);
}

namespace game::ai::agents {
/* 0x5038A0 (thiscall, no argument; ret 0): ResetCountUnlessSectorRecordNear. The owner's sector number (+0x104) is searched
   on the ring of 15 around the count position (countLo, countHi) with 0x508C90; when no cell of the ring has a record with
   that low word, the count position is cleared to 0. The name is a guess from the test and the position fields. */
void CAIAgentAttack::ResetCountUnlessSectorRecordNear()
{
    if (!game::ai::RingFindsRecordLow(&this->countLo, &this->countHi, this->owner->sectorNumber, 0xF)) {
        this->countLo = 0;
        this->countHi = 0;
    }
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentAttack_ResetCountUnlessSectorRecordNear(CAIAgentAttack *self)
{
    self->ResetCountUnlessSectorRecordNear();
}
