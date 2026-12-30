/*
 * CAIAgentDarkTribeAttack_Tick.cpp - the tick of the Dark Tribe's attack agent (CAIAgentDarkTribeAttack.hpp, slot 1, 0x502BC0):
 * the state machine of the trace strings "DarkAttack %i: ..." (the player index is the argument). The helpers are in
 * CAIAgentDarkTribeAttack_Helpers.cpp; the attack's start 0x5023F0 is in CAIAgentDarkTribeAttack_Start.cpp and the attack's
 * check 0x502840 is Check (CAIAgentDarkTribeAttack_Check.cpp). 0x5020F0 is OrderKindList (_Helpers.cpp).
 *
 * States (the state at +0x28; the trace text of each transition is in the comments):
 *   0 IDLE: the player's attack count (record P+0) is above zero, the tick is above nextTime and above P+4 * 840, and a node of
 *     the attack list (0x501D50) is counted: SetCandidate(0, 1, 0) (state 1 when no kind-0 node), returns 0xA000.
 *   1 CHECK: the locate and the finder (the object at 0x65FE28): the position is the owner's (+0xF8, +0xFC). With the flag
 *     (kind-0 node) the bucket checks (0x501E40) and OrderKindList(1) (0x5020F0) go to WAIT; without it the order 3
 *     (0x501F60) goes to WAIT, or the attack is aborted ("CHECK aborted attack": reset).
 *   2 WAIT: with targets above zero and a kind-0 node, the nodes are checked (0x501DE0) and 0x5025A0 (1) runs, then state 3
 *     (returns 0x10000). Otherwise the flagged nodes are counted (0x502620): above zero and the order 9 (0x501FE0) goes to 4
 *     (ATTACK); below zero stays; zero aborts ("WAIT aborted attack": reset).
 *   3 INIT_ATTACK: 0x502070 (flagged orders) and state 4.
 *   4 ATTACK: with targets above zero and a kind-0 node, the original check 0x502840 must be zero, then 0x5023F0 (0, 1) and
 *     state 5. Otherwise the targets are cleared and 0x502840 must be zero, then state 6.
 *   5 WAIT_FOR_RETURN: targets above zero, the bucket checks (0x501E40), the position, then OrderKindList(0): a
 *     non-zero result goes to 6, a zero result sends the mode 0xA order (0x501EF0) and goes to 6.
 *   6 RETURN: with targets above zero, the nodes checked (0x501DE0), 0x5025A0 (0) and state 7 (returns 0x10000). Otherwise the
 *     flagged nodes are counted (0x502620): below zero stays, else reset ("Finished Attack - FOOT").
 *   7 Finished: reset (0x502740 and Init), the position is cleared, and each bucket 7 node of mode 0xA gets order 0 and its
 *     link order 6 (the link is set by 0x514760 with 2).
 *   Any other state: reset.
 * The state is set by Init to 0 (the reset). The return value is 0xA000 (IDLE -> CHECK), 0x10000 (WAIT -> INIT_ATTACK,
 * RETURN -> Finished) or 0.
 */
#include "game/ai/darktribe/CAIShaman.hpp"
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::darktribe::CAIAgentDarkTribeAttack;
using game::ai::SAIOwnerIterator;
using game::ai::taskforce::CAITaskForce;

namespace game::ai::darktribe {

/* the trace texts of the transitions (the original's strings; the argument is the player index) */
#define AI_DT_ATTACK_TRACE_IDLE_CHECK       ("DarkAttack %i: IDLE -> CHECK")  /* 'DarkAttack %i: IDLE -> CHECK' */
#define AI_DT_ATTACK_TRACE_MK_CHECK_WAIT    ("DarkAttack %i: MK: CHECK -> WAIT")  /* 'DarkAttack %i: MK: CHECK -> WAIT' */
#define AI_DT_ATTACK_TRACE_CHECK_WAIT       ("DarkAttack %i: CHECK -> WAIT")  /* 'DarkAttack %i: CHECK -> WAIT' */
#define AI_DT_ATTACK_TRACE_CHECK_ABORTED    ("DarkAttack %i: CHECK aborted attack")  /* 'DarkAttack %i: CHECK aborted attack' */
#define AI_DT_ATTACK_TRACE_MK_WAIT_INIT     ("DarkAttack %i: MK: WAIT -> INIT_ATTACK")  /* 'DarkAttack %i: MK: WAIT -> INIT_ATTACK' */
#define AI_DT_ATTACK_TRACE_WAIT_ATTACK      ("DarkAttack %i: WAIT -> ATTACK")  /* 'DarkAttack %i: WAIT -> ATTACK' */
#define AI_DT_ATTACK_TRACE_WAIT_ABORTED     ("DarkAttack %i: WAIT aborted attack")  /* 'DarkAttack %i: WAIT aborted attack' */
#define AI_DT_ATTACK_TRACE_MK_INIT_ATTACK   ("DarkAttack %i: MK: INIT_ATTACK -> ATTACK")  /* 'DarkAttack %i: MK: INIT_ATTACK -> ATTACK' */
#define AI_DT_ATTACK_TRACE_MK_ATTACK_WAIT   ("DarkAttack %i: MK: ATTACK -> WAIT_FOR_RETURN")  /* 'DarkAttack %i: MK: ATTACK -> WAIT_FOR_RETURN' */
#define AI_DT_ATTACK_TRACE_ATTACK_RETURN    ("DarkAttack %i: ATTACK -> RETURN")  /* 'DarkAttack %i: ATTACK -> RETURN' */
#define AI_DT_ATTACK_TRACE_MK_WAIT_RETURN   ("DarkAttack %i: MK: WAIT_FOR_RETURN -> RETURN")  /* 'DarkAttack %i: MK: WAIT_FOR_RETURN -> RETURN' */
#define AI_DT_ATTACK_TRACE_WAIT_RETURN_FOOT ("DarkAttack %i: WAIT_FOR_RETURN -> RETURN - FOOT")  /* 'DarkAttack %i: WAIT_FOR_RETURN -> RETURN - FOOT' */
#define AI_DT_ATTACK_TRACE_MK_FINISHED      ("DarkAttack %i: MK: Finished Attack")  /* 'DarkAttack %i: MK: Finished Attack' */
#define AI_DT_ATTACK_TRACE_FINISHED_FOOT    ("DarkAttack %i: Finished Attack - FOOT")  /* 'DarkAttack %i: Finished Attack - FOOT' */

#define AI_DT_ATTACK_STATE_IDLE           0
#define AI_DT_ATTACK_STATE_CHECK          1
#define AI_DT_ATTACK_STATE_WAIT           2
#define AI_DT_ATTACK_STATE_INIT_ATTACK    3
#define AI_DT_ATTACK_STATE_ATTACK         4
#define AI_DT_ATTACK_STATE_WAIT_RETURN    5
#define AI_DT_ATTACK_STATE_RETURN         6
#define AI_DT_ATTACK_STATE_FINISHED       7
#define AI_DT_ATTACK_RESULT_START         0xA000    /* IDLE -> CHECK */
#define AI_DT_ATTACK_RESULT_STEP          0x10000   /* WAIT -> INIT_ATTACK, RETURN -> Finished */
#define AI_DT_ATTACK_RECORD_ATTACKS       0         /* the player record's attack count (P+0) */
#define AI_DT_ATTACK_RECORD_TIME          1         /* the player record's time (P+4, times 840) */
#define AI_DT_ATTACK_ORDER_FINISHED       0         /* the order of the finished attack's nodes (mode 0) */
#define AI_DT_ATTACK_ORDER_LINK_SIX       6         /* the order of a link (mode 6) */
#define AI_DT_ATTACK_ORDER_ALL_MODE_A     0xA0      /* the flags' mode of the finished attack's nodes (0xA0 >> 4 = 0xA) */
#define AI_DT_ATTACK_ORDER_BUCKET         7         /* the bucket of the attack's nodes */
#define AI_DT_ATTACK_MODE_TEN             0xA       /* the mode of 0x501EF0 and of the flag set in the abort path */
#define AI_DT_ATTACK_MODE_THREE           3         /* the mode of the flag set in CHECK -> WAIT */

/* the attack finder object (0x65FE28) and its slot 0: the player, the kind, the two position fields, the flag */
#define AI_DT_ATTACK_FINDER_CALL(obj, p, kind, x, y, flag) \
    (static_cast<game::ai::darktribe::CAIShaman *>(obj)->Search((p), (kind), reinterpret_cast<int32_t *>(x), reinterpret_cast<int32_t *>(y), (flag)))

/* the state's reset (0x502740 and Init 0x501CE0), the end of the failed transitions (private member of the agent) */
uint32_t CAIAgentDarkTribeAttack::Reset()
{
    ClearFlags();
    Init();
    return 0;
}

/* test switch (not part of the original): S4REBUILD_ATTACK_GATE_DIV=N divides the IDLE gate (the record time times 840) by N,
   so an attack starts early in a test run. Read once; unset, zero or not a number means the original gate (divisor 0). */
static uint32_t AttackGateDivisor(void)
{
    static uint32_t divisor = 0;
    static bool readDone = false;
    if (!readDone) {
        readDone = true;
        char environmentValue[16];
        if (GetEnvironmentVariableA("S4REBUILD_ATTACK_GATE_DIV", environmentValue, sizeof environmentValue)) {
            int parsedDivisor = atoi(environmentValue);
            if (parsedDivisor > 0)
                divisor = static_cast<uint32_t>(parsedDivisor);
        }
    }
    return divisor;
}

/* test switch (not part of the original): S4REBUILD_ATTACK_GATE_OFF=1 passes the two time gates of IDLE at once (the next time
   and the record's time); the other IDLE checks stay. Read once; unset or any other value is the original gate. */
static bool AttackGateOff(void)
{
    static bool off = false;
    static bool readDone = false;
    if (!readDone) {
        readDone = true;
        char environmentValue[16];
        if (GetEnvironmentVariableA("S4REBUILD_ATTACK_GATE_OFF", environmentValue, sizeof environmentValue))
            off = (environmentValue[0] == '1' && environmentValue[1] == '\0');
    }
    return off;
}

/* 0x502BC0 (slot 1, ret 8, thiscall): the attack tick. The arguments are not read. See the file header for the states. */
uint32_t CAIAgentDarkTribeAttack::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    game::ai::sectors::CAIDarkTribeSectorAI *owner = this->owner;
    uint32_t p = owner->PlayerIndex();
    uint32_t state = this->state;
    if (state > AI_DT_ATTACK_STATE_FINISHED)
        return Reset();

    switch (state) {
    case AI_DT_ATTACK_STATE_IDLE: {
        uint8_t *record = AIPlayerRecord(p);
        if (*reinterpret_cast<int32_t *>(record + AI_DT_ATTACK_RECORD_ATTACKS * 4) <= 0)
            return 0;
        uint32_t now = game::ai::CAIMain::GameTick();
        uint32_t nextGate = this->nextTime;
        int32_t limit = *reinterpret_cast<int32_t *>(record + AI_DT_ATTACK_RECORD_TIME * 4) * AI_PLAYER_TIME_FACTOR;
        if (uint32_t divisor = AttackGateDivisor()) {
            /* test switch only (S4REBUILD_ATTACK_GATE_DIV): both gates, the next time and the record's time, are divided */
            nextGate /= divisor;
            limit /= static_cast<int32_t>(divisor);
        }
        if (AttackGateOff()) { /* test switch: both time gates pass */
            nextGate = 0;
            limit = -1;
        }
        if (now <= nextGate)
            return 0;
        if (static_cast<int32_t>(now) <= limit)
            return 0;
        if (!HasCountedNode())
            return 0;
        S4R_Trace(AI_DT_ATTACK_TRACE_IDLE_CHECK, p);
        SetCandidate(0, 1, 0);
        return AI_DT_ATTACK_RESULT_START;
    }
    case AI_DT_ATTACK_STATE_CHECK: {
        /* the original stores this flag as a byte and passes it to the finder as a dword, whose upper bytes it never writes
           (BUGS.md 115); the rebuild passes a clean 0 or 1, not the stale upper bytes */
        uint32_t flag = HasKindNode(0) ? 1u : 0u;
        if (!HasCountedNode())
            return 0;
        this->pos.x = owner->posX;
        this->pos.y = owner->posY;
        if (!AI_DT_ATTACK_FINDER_CALL(game::roles::settlers::CShamanRole::Manager(), p, this->candidateKind, &this->pos.x, &this->pos.y, flag))
            return 0;
        if (flag != 0) {
            if (!BucketsReady())
                return 0;
            this->targets = OrderKindList(1);
            if (static_cast<int32_t>(this->targets) <= 0)
                return 0;
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_CHECK_WAIT, p);
            this->state = AI_DT_ATTACK_STATE_WAIT;
            return 0;
        }
        if (static_cast<int32_t>(OrderLinked()) <= 0) {
            S4R_Trace(AI_DT_ATTACK_TRACE_CHECK_ABORTED, p);
            return Reset();
        }
        S4R_Trace(AI_DT_ATTACK_TRACE_CHECK_WAIT, p);
        SetFlagByMode(AI_DT_ATTACK_MODE_THREE);
        this->state = AI_DT_ATTACK_STATE_WAIT;
        return 0;
    }
    case AI_DT_ATTACK_STATE_WAIT: {
        if (static_cast<int32_t>(this->targets) > 0 && HasKindNode(0)) {
            if (!NodesReady())
                return 0;
            CountMode8(1);
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_WAIT_INIT, p);
            this->state = AI_DT_ATTACK_STATE_INIT_ATTACK;
            return AI_DT_ATTACK_RESULT_STEP;
        }
        int32_t flagged = CountFlagged();
        if (flagged < 0)
            return 0;
        if (flagged > 0 && OrderNine() != 0) {
            S4R_Trace(AI_DT_ATTACK_TRACE_WAIT_ATTACK, p);
            this->state = AI_DT_ATTACK_STATE_ATTACK;
            return 0;
        }
        S4R_Trace(AI_DT_ATTACK_TRACE_WAIT_ABORTED, p);
        return Reset();
    }
    case AI_DT_ATTACK_STATE_INIT_ATTACK:
        OrderFlagged();
        S4R_Trace(AI_DT_ATTACK_TRACE_MK_INIT_ATTACK, p);
        this->state = AI_DT_ATTACK_STATE_ATTACK;
        return 0;
    case AI_DT_ATTACK_STATE_ATTACK: {
        if (static_cast<int32_t>(this->targets) > 0 && HasKindNode(0)) {
            if (this->Check() > 0)
                return 0;
            this->StartAttack(0, 1);
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_ATTACK_WAIT, p);
            this->state = AI_DT_ATTACK_STATE_WAIT_RETURN;
            return 0;
        }
        this->targets = 0;
        if (this->Check() > 0)
            return 0;
        S4R_Trace(AI_DT_ATTACK_TRACE_ATTACK_RETURN, p);
        this->state = AI_DT_ATTACK_STATE_RETURN;
        return 0;
    }
    case AI_DT_ATTACK_STATE_WAIT_RETURN: {
        if (static_cast<int32_t>(this->targets) <= 0)
            return 0;
        if (!BucketsReady())
            return 0;
        this->pos.x = owner->posX;
        this->pos.y = owner->posY;
        if (OrderKindList(0) != 0) {
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_WAIT_RETURN, p);
        } else {
            OrderMode(AI_DT_ATTACK_MODE_TEN);
            S4R_Trace(AI_DT_ATTACK_TRACE_WAIT_RETURN_FOOT, p);
        }
        this->state = AI_DT_ATTACK_STATE_RETURN;
        return 0;
    }
    case AI_DT_ATTACK_STATE_RETURN: {
        if (static_cast<int32_t>(this->targets) > 0) {
            if (!NodesReady())
                return 0;
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_FINISHED, p);
            CountMode8(0);
            this->state = AI_DT_ATTACK_STATE_FINISHED;
            return AI_DT_ATTACK_RESULT_STEP;
        }
        if (CountFlagged() < 0)
            return 0;
        S4R_Trace(AI_DT_ATTACK_TRACE_FINISHED_FOOT, p);
        return Reset();
    }
    default:
        break;
    }

    /* state 7 (Finished): the reset, then the orders of the mode 0xA nodes (and of their links) */
    ClearFlags();
    Init();
    this->pos.x = 0;
    this->pos.y = 0;
    SAIOwnerIterator it;
    it.Begin(&owner->group, AI_DT_ATTACK_ORDER_BUCKET);
    while (it.Next()) {
        CAITaskForce *node = it.cur;
        if ((node->flags & 0xFF0) == AI_DT_ATTACK_ORDER_ALL_MODE_A) {
            node->CallSlot8(AI_DT_ATTACK_ORDER_FINISHED, 0, 0);
            CAITaskForce *link = node->partner;
            if (link != nullptr) {
                link->SetSubtype(2);
                link->CallSlot8(AI_DT_ATTACK_ORDER_LINK_SIX, 0, 0);
            }
        }
    }
    return 0;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Tick(CAIAgentDarkTribeAttack *self, uint32_t now, uint32_t budget)
{
    return self->CAIAgentDarkTribeAttack::Tick(now, budget);
}
