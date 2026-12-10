/*
 * CAIAgentDarkTribeAttack_Tick.cpp - the tick of the Dark Tribe's attack agent (CAIAgentDarkTribeAttack.hpp, slot 1, 0x502BC0):
 * the state machine of the trace strings "DarkAttack %i: ..." (the player index is the argument). The helpers are in
 * CAIAgentDarkTribeAttack_Helpers.cpp; the three original calls 0x5020F0 (targets), 0x5023F0 (the attack's start) and 0x502840
 * (the attack's check) stay original (not rebuilt, by size).
 *
 * States (the state at +0x28; the trace text of each transition is in the comments):
 *   0 IDLE: the player's attack count (record P+0) is above zero, the tick is above nextTime and above P+4 * 840, and a node of
 *     the attack list (0x501D50) is counted: SetCandidate(0, 1, 0) (state 1 when no kind-0 node), returns 0xA000.
 *   1 CHECK: the locate and the finder (the object at 0x65FE28): the position is the owner's (+0xF8, +0xFC). With the flag
 *     (kind-0 node) the bucket checks (0x501E40) and the original targets (0x5020F0, 1) go to WAIT; without it the order 3
 *     (0x501F60) goes to WAIT, or the attack is aborted ("CHECK aborted attack": reset).
 *   2 WAIT: with targets above zero and a kind-0 node, the nodes are checked (0x501DE0) and 0x5025A0 (1) runs, then state 3
 *     (returns 0x10000). Otherwise the flagged nodes are counted (0x502620): above zero and the order 9 (0x501FE0) goes to 4
 *     (ATTACK); below zero stays; zero aborts ("WAIT aborted attack": reset).
 *   3 INIT_ATTACK: 0x502070 (flagged orders) and state 4.
 *   4 ATTACK: with targets above zero and a kind-0 node, the original check 0x502840 must be zero, then 0x5023F0 (0, 1) and
 *     state 5. Otherwise the targets are cleared and 0x502840 must be zero, then state 6.
 *   5 WAIT_FOR_RETURN: targets above zero, the bucket checks (0x501E40), the position, then the original 0x5020F0 (0): a
 *     non-zero result goes to 6, a zero result sends the mode 0xA order (0x501EF0) and goes to 6.
 *   6 RETURN: with targets above zero, the nodes checked (0x501DE0), 0x5025A0 (0) and state 7 (returns 0x10000). Otherwise the
 *     flagged nodes are counted (0x502620): below zero stays, else reset ("Finished Attack - FOOT").
 *   7 Finished: reset (0x502740 and Init), the position is cleared, and each bucket 7 node of mode 0xA gets order 0 and its
 *     link order 6 (the link is set by 0x514760 with 2).
 *   Any other state: reset.
 * The state is set by Init to 0 (the reset). The return value is 0xA000 (IDLE -> CHECK), 0x10000 (WAIT -> INIT_ATTACK,
 * RETURN -> Finished) or 0.
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/SAIOwnerNode.hpp"

using game::ai::CAIAgentDarkTribeAttack;
using game::ai::SAIOwnerIterator;
using game::ai::SAIOwnerNode;

/* the trace texts of the transitions (the original's strings; the argument is the player index) */
#define AI_DT_ATTACK_TRACE_IDLE_CHECK       ((const char *)0x0065E4D0)  /* 'DarkAttack %i: IDLE -> CHECK' */
#define AI_DT_ATTACK_TRACE_MK_CHECK_WAIT    ((const char *)0x0065E4AC)  /* 'DarkAttack %i: MK: CHECK -> WAIT' */
#define AI_DT_ATTACK_TRACE_CHECK_WAIT       ((const char *)0x0065E48C)  /* 'DarkAttack %i: CHECK -> WAIT' */
#define AI_DT_ATTACK_TRACE_CHECK_ABORTED    ((const char *)0x0065E468)  /* 'DarkAttack %i: CHECK aborted attack' */
#define AI_DT_ATTACK_TRACE_MK_WAIT_INIT     ((const char *)0x0065E440)  /* 'DarkAttack %i: MK: WAIT -> INIT_ATTACK' */
#define AI_DT_ATTACK_TRACE_WAIT_ATTACK      ((const char *)0x0065E420)  /* 'DarkAttack %i: WAIT -> ATTACK' */
#define AI_DT_ATTACK_TRACE_WAIT_ABORTED     ((const char *)0x0065E3FC)  /* 'DarkAttack %i: WAIT aborted attack' */
#define AI_DT_ATTACK_TRACE_MK_INIT_ATTACK   ((const char *)0x0065E3D0)  /* 'DarkAttack %i: MK: INIT_ATTACK -> ATTACK' */
#define AI_DT_ATTACK_TRACE_MK_ATTACK_WAIT   ((const char *)0x0065E3A0)  /* 'DarkAttack %i: MK: ATTACK -> WAIT_FOR_RETURN' */
#define AI_DT_ATTACK_TRACE_ATTACK_RETURN    ((const char *)0x0065E380)  /* 'DarkAttack %i: ATTACK -> RETURN' */
#define AI_DT_ATTACK_TRACE_MK_WAIT_RETURN   ((const char *)0x0065E350)  /* 'DarkAttack %i: MK: WAIT_FOR_RETURN -> RETURN' */
#define AI_DT_ATTACK_TRACE_WAIT_RETURN_FOOT ((const char *)0x0065E320)  /* 'DarkAttack %i: WAIT_FOR_RETURN -> RETURN - FOOT' */
#define AI_DT_ATTACK_TRACE_MK_FINISHED      ((const char *)0x0065E2FC)  /* 'DarkAttack %i: MK: Finished Attack' */
#define AI_DT_ATTACK_TRACE_FINISHED_FOOT    ((const char *)0x0065E2D4)  /* 'DarkAttack %i: Finished Attack - FOOT' */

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

/* the original's functions the tick calls (not rebuilt; thiscall) */
#define FUN_005020F0_Targets ((int32_t (CC_THISCALL *)(void *self, uint32_t arg))0x005020F0)
#define FUN_00502840_Check   ((int32_t (CC_THISCALL *)(void *self))0x00502840)
#define AI_DT_ATTACK_FINDER  GAME_VAR(void *, 0x0065FE28)

/* the attack finder object (0x65FE28) and its slot 0: the player, the kind, the two position fields, the flag */
#define AI_DT_ATTACK_FINDER_CALL(obj, p, kind, x, y, flag) \
    ((uint8_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t *, uint32_t *, uint32_t))VFUNC((obj), 0))((obj), (p), (kind), (x), (y), (flag))

/* the state's reset (0x502740 and Init 0x501CE0), the end of the failed transitions */
static uint32_t ResetAttack(CAIAgentDarkTribeAttack *self)
{
    S4R_CAIAgentDarkTribeAttack_ClearFlags(self);
    S4R_CAIAgentDarkTribeAttack_Init(self);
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
        char v[16];
        if (GetEnvironmentVariableA("S4REBUILD_ATTACK_GATE_DIV", v, sizeof v)) {
            int n = atoi(v);
            if (n > 0)
                divisor = static_cast<uint32_t>(n);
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
        char v[16];
        if (GetEnvironmentVariableA("S4REBUILD_ATTACK_GATE_OFF", v, sizeof v))
            off = (v[0] == '1' && v[1] == '\0');
    }
    return off;
}

/* 0x502BC0 (slot 1, ret 8, thiscall): the attack tick. The arguments are not read. See the file header for the states. */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Tick(CAIAgentDarkTribeAttack *self, uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    void *owner = self->owner;
    uint32_t p = AIOwnerPlayerIndex(owner);
    uint32_t state = self->state;
    if (state > AI_DT_ATTACK_STATE_FINISHED)
        return ResetAttack(self);

    switch (state) {
    case AI_DT_ATTACK_STATE_IDLE: {
        uint8_t *record = AIPlayerRecord(p);
        if (*reinterpret_cast<int32_t *>(record + AI_DT_ATTACK_RECORD_ATTACKS * 4) <= 0)
            return 0;
        uint32_t now = AI_GAME_TICK;
        uint32_t nextGate = self->nextTime;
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
        if (!S4R_CAIAgentDarkTribeAttack_HasCountedNode(self))
            return 0;
        S4R_Trace(AI_DT_ATTACK_TRACE_IDLE_CHECK, p);
        S4R_CAIAgentDarkTribeAttack_SetCandidate(self, 0, 1, 0);
        return AI_DT_ATTACK_RESULT_START;
    }
    case AI_DT_ATTACK_STATE_CHECK: {
        /* the original stores this flag as a byte and passes it to the finder as a dword, whose upper bytes it never writes
           (BUGS.md 115); the rebuild passes a clean 0 or 1, not the stale upper bytes */
        uint32_t flag = S4R_CAIAgentDarkTribeAttack_HasKindNode(self, 0) ? 1u : 0u;
        if (!S4R_CAIAgentDarkTribeAttack_HasCountedNode(self))
            return 0;
        self->posX = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(owner) + 0xF8);
        self->posY = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(owner) + 0xFC);
        if (!AI_DT_ATTACK_FINDER_CALL(AI_DT_ATTACK_FINDER, p, self->valueA, &self->posX, &self->posY, flag))
            return 0;
        if (flag != 0) {
            if (!S4R_CAIAgentDarkTribeAttack_BucketsReady(self))
                return 0;
            self->targets = static_cast<uint32_t>(FUN_005020F0_Targets(self, 1));
            if (static_cast<int32_t>(self->targets) <= 0)
                return 0;
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_CHECK_WAIT, p);
            self->state = AI_DT_ATTACK_STATE_WAIT;
            return 0;
        }
        if (static_cast<int32_t>(S4R_CAIAgentDarkTribeAttack_OrderLinked(self)) <= 0) {
            S4R_Trace(AI_DT_ATTACK_TRACE_CHECK_ABORTED, p);
            return ResetAttack(self);
        }
        S4R_Trace(AI_DT_ATTACK_TRACE_CHECK_WAIT, p);
        S4R_CAIAgentDarkTribeAttack_SetFlagByMode(self, AI_DT_ATTACK_MODE_THREE);
        self->state = AI_DT_ATTACK_STATE_WAIT;
        return 0;
    }
    case AI_DT_ATTACK_STATE_WAIT: {
        if (static_cast<int32_t>(self->targets) > 0 && S4R_CAIAgentDarkTribeAttack_HasKindNode(self, 0)) {
            if (!S4R_CAIAgentDarkTribeAttack_NodesReady(self))
                return 0;
            S4R_CAIAgentDarkTribeAttack_CountMode8(self, 1);
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_WAIT_INIT, p);
            self->state = AI_DT_ATTACK_STATE_INIT_ATTACK;
            return AI_DT_ATTACK_RESULT_STEP;
        }
        int32_t flagged = S4R_CAIAgentDarkTribeAttack_CountFlagged(self);
        if (flagged < 0)
            return 0;
        if (flagged > 0 && S4R_CAIAgentDarkTribeAttack_OrderNine(self) != 0) {
            S4R_Trace(AI_DT_ATTACK_TRACE_WAIT_ATTACK, p);
            self->state = AI_DT_ATTACK_STATE_ATTACK;
            return 0;
        }
        S4R_Trace(AI_DT_ATTACK_TRACE_WAIT_ABORTED, p);
        return ResetAttack(self);
    }
    case AI_DT_ATTACK_STATE_INIT_ATTACK:
        S4R_CAIAgentDarkTribeAttack_OrderFlagged(self);
        S4R_Trace(AI_DT_ATTACK_TRACE_MK_INIT_ATTACK, p);
        self->state = AI_DT_ATTACK_STATE_ATTACK;
        return 0;
    case AI_DT_ATTACK_STATE_ATTACK: {
        if (static_cast<int32_t>(self->targets) > 0 && S4R_CAIAgentDarkTribeAttack_HasKindNode(self, 0)) {
            if (FUN_00502840_Check(self) > 0)
                return 0;
            FUN_005023F0_Original(self, 0, 1);
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_ATTACK_WAIT, p);
            self->state = AI_DT_ATTACK_STATE_WAIT_RETURN;
            return 0;
        }
        self->targets = 0;
        if (FUN_00502840_Check(self) > 0)
            return 0;
        S4R_Trace(AI_DT_ATTACK_TRACE_ATTACK_RETURN, p);
        self->state = AI_DT_ATTACK_STATE_RETURN;
        return 0;
    }
    case AI_DT_ATTACK_STATE_WAIT_RETURN: {
        if (static_cast<int32_t>(self->targets) <= 0)
            return 0;
        if (!S4R_CAIAgentDarkTribeAttack_BucketsReady(self))
            return 0;
        self->posX = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(owner) + 0xF8);
        self->posY = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(owner) + 0xFC);
        if (FUN_005020F0_Targets(self, 0) != 0) {
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_WAIT_RETURN, p);
        } else {
            S4R_CAIAgentDarkTribeAttack_OrderMode(self, AI_DT_ATTACK_MODE_TEN);
            S4R_Trace(AI_DT_ATTACK_TRACE_WAIT_RETURN_FOOT, p);
        }
        self->state = AI_DT_ATTACK_STATE_RETURN;
        return 0;
    }
    case AI_DT_ATTACK_STATE_RETURN: {
        if (static_cast<int32_t>(self->targets) > 0) {
            if (!S4R_CAIAgentDarkTribeAttack_NodesReady(self))
                return 0;
            S4R_Trace(AI_DT_ATTACK_TRACE_MK_FINISHED, p);
            S4R_CAIAgentDarkTribeAttack_CountMode8(self, 0);
            self->state = AI_DT_ATTACK_STATE_FINISHED;
            return AI_DT_ATTACK_RESULT_STEP;
        }
        if (S4R_CAIAgentDarkTribeAttack_CountFlagged(self) < 0)
            return 0;
        S4R_Trace(AI_DT_ATTACK_TRACE_FINISHED_FOOT, p);
        return ResetAttack(self);
    }
    default:
        break;
    }

    /* state 7 (Finished): the reset, then the orders of the mode 0xA nodes (and of their links) */
    S4R_CAIAgentDarkTribeAttack_ClearFlags(self);
    S4R_CAIAgentDarkTribeAttack_Init(self);
    self->posX = 0;
    self->posY = 0;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_ORDER_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if ((node->flags & 0xFF0) == AI_DT_ATTACK_ORDER_ALL_MODE_A) {
            AI_NODE_ORDER(node, AI_DT_ATTACK_ORDER_FINISHED, 0, 0);
            SAIOwnerNode *link = static_cast<SAIOwnerNode *>(node->squadLink);
            if (link != nullptr) {
                FUN_00514760_Set(link, 2);
                AI_NODE_ORDER(link, AI_DT_ATTACK_ORDER_LINK_SIX, 0, 0);
            }
        }
    }
    return 0;
}
