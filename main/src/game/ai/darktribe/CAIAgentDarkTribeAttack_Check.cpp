/*
 * CAIAgentDarkTribeAttack_Check.cpp - the attack's check 0x502840 (CAIAgentDarkTribeAttack::Check): thiscall, no stack
 * arguments, ret 0, returns a signed int. The tick calls it (this->Check()) in the ATTACK state.
 *
 * Results: 1 when the check sets state 5 or 6 (the attack starts or the return begins), -1 when it orders the nodes and
 * stays in the state, otherwise the count of the visited nodes of the mode (below zero or zero stops the tick's attack).
 *
 * The original's calls: the attack's helpers (rebuilt members), the bucket 7 iterator (SAIOwnerIterator), the owner's
 * position, the world map's word table (0x6829A4) and object table (0x738A4C), the sub-kind score 0x431AF0 (rebuilt as
 * S4R_CAIShaman_SubKindScore), the building search (CBuildingLists::FirstObject, rebuilt), the distance 0x5080A0 (rebuilt),
 * the random generator (AIRandom, 0x7D894C), the target search 0x5020F0 (not rebuilt: called through its address) and the
 * attack finder (the object at 0x65FE28; vtable slots 1, 2 and 3 are called with the original arguments).
 *
 * Node flow of the scan (the mode of the nodes is 0xE with targets above zero, else 9; the nodes are the bucket 7 nodes of
 * that mode, each counted):
 *   - FirstMemberPosition gives (x, y). The flag is 1 when the node's kind (+0x37) is not 2 and there are no targets;
 *     otherwise one draw: flag = (draw + flagsStamp + 0xB9 < now) with draw = (the generator's step >> 16) & 0x7F.
 *   - The cell (y * W + x of the agent's position) gives a word of table 0x6829A4. Zero: the finder's slot 3 with
 *     (&pos.x, &pos.y, 2) must give 0, else the flag decides. Nonzero: the object's type byte (+0xA) must be 0x10 and its
 *     kind (vtable slot 15) must not be 0x14 or 7 unless its bytes +0x45 are not above +0x46 (otherwise the flag decides).
 *   - A node that passes takes the target search: the building (FirstObject(player, 0x50)) with flag bit 25 gives its
 *     sub-kind score; a nonzero score goes to the finder's slot 2. Otherwise the finder's slot 1 (player, 0x20) gives the
 *     target; when that fails and the node's packed position is more than 8 away (Distance) slot 1 is asked again.
 *   - A found target orders the node (mode 0xE or 9, the packed target, 0). Without one: with targets and HasKindNode(0),
 *     StartAttack(0, 1) and state 5; else the node is ordered (7, the owner's packed position, 0) and state 6. Both
 *     decrement the count.
 *
 * The EH frame of the original is not used (the body has none).
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/darktribe/CAIShaman.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/settlers/CShamanRole.hpp"

using game::ai::darktribe::CAIAgentDarkTribeAttack;
using game::ai::SAIOwnerIterator;
using game::ai::taskforce::CAITaskForce;

namespace game::ai::darktribe {

#define AI_DT_CHECK_BUCKET             7       /* the bucket of the attack's nodes (the iterator's index) */
#define AI_DT_CHECK_MODE_BIG           0xE     /* the node mode with targets above zero (order 0xE) */
#define AI_DT_CHECK_MODE_NONE          9       /* the node mode without targets (order 9) */
#define AI_DT_CHECK_ORDER_HOME         7       /* the order of the node that goes home without a target */
#define AI_DT_CHECK_STATE_WAIT_RETURN  5       /* the state set by the start of the attack */
#define AI_DT_CHECK_STATE_RETURN       6       /* the state set when the return begins */
#define AI_DT_CHECK_KIND_DRAWS         2       /* a node of this kind (+0x37) always takes the draw */
#define AI_DT_CHECK_BUILDING_KIND      0x50    /* the kind given to CBuildingLists::FirstObject */
#define AI_DT_CHECK_FINDER_MODE        0x20    /* the second argument of the finder's slot 1 */
#define AI_DT_CHECK_FINDER_SLOT_ONE    1       /* the finder's slots: 1 the target, 2 the score, 3 the cell */
#define AI_DT_CHECK_FINDER_SLOT_TWO    2
#define AI_DT_CHECK_FINDER_SLOT_THREE  3
#define AI_DT_CHECK_FINDER_CELL_MODE   2       /* the third argument of the finder's slot 3 */
#define AI_DT_CHECK_KIND_SLOT          0xF     /* the object's vtable slot 15: its kind */
#define AI_DT_CHECK_OBJ_TYPE_OFFSET    0x0A    /* the object's type byte (0x10 is the building type this check takes) */
#define AI_DT_CHECK_OBJ_TYPE_VALUE     0x10
#define AI_DT_CHECK_OBJ_FLAGS_OFFSET   0x14    /* the object's flags word (bit 25: the building has a role with a score) */
#define AI_DT_CHECK_OBJ_FLAG_BIT25     0x02000000u
#define AI_DT_CHECK_OBJ_ROLE_OFFSET    0x58    /* the object's role (the sub-object the score reads) */
#define AI_DT_CHECK_OBJ_BYTE_A         0x45    /* the object's byte 0x45 (compared with byte 0x46) */
#define AI_DT_CHECK_OBJ_BYTE_B         0x46
#define AI_DT_CHECK_KIND_A             0x14    /* the object kinds that take the byte comparison */
#define AI_DT_CHECK_KIND_B             7
#define AI_DT_CHECK_DRAW_BASE          0xB9    /* the draw's base added to the node's stamp */
#define AI_DT_CHECK_DRAW_MASK          0x7F
#define AI_DT_CHECK_NEAR_LIMIT         8       /* the distance above which the finder's slot 1 is asked again */
#define AI_DT_CHECK_OBJECT_TABLE       0x00738A4Cu  /* the object table (pointers by id) */
#define AI_DT_CHECK_WORD_TABLE_GLOBAL  0x006829A4u  /* the word table of the cells (the object id of a cell) */
#define AI_DT_CHECK_WIDTH_GLOBAL       0x006829A8u  /* the map width (the stride of the cell index) */

/* the original's target search 0x5020F0 (thiscall, one argument, ret 4; not rebuilt) */
#define AI_DT_CHECK_ORIGINAL_TARGETS ((int32_t (CC_THISCALL *)(void *self, uint32_t arg))0x005020F0)

/* the attack finder (the manager at 0x65FE28, see CShamanRole::Manager): slot 1 (player, mode, &x, &y), slot 2 (&x, &y, score),
   slot 3 (&x, &y, 2); all thiscall. Slot 1 returns al, the others eax. */
#define AI_DT_CHECK_FINDER_1(mgr, p, mode, x, y) \
    ((uint8_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t *, uint32_t *))VFUNC((mgr), AI_DT_CHECK_FINDER_SLOT_ONE))((mgr), (p), (mode), (x), (y))
#define AI_DT_CHECK_FINDER_2(mgr, x, y, score) \
    ((uint32_t (CC_THISCALL *)(void *, uint32_t *, uint32_t *, uint32_t))VFUNC((mgr), AI_DT_CHECK_FINDER_SLOT_TWO))((mgr), (x), (y), (score))
#define AI_DT_CHECK_FINDER_3(mgr, x, y, mode) \
    ((uint32_t (CC_THISCALL *)(void *, uint32_t *, uint32_t *, uint32_t))VFUNC((mgr), AI_DT_CHECK_FINDER_SLOT_THREE))((mgr), (x), (y), (mode))

/* 0x502840 (thiscall, ret 0; returns the signed count or 1 / -1, see the file header) */
int32_t CAIAgentDarkTribeAttack::Check()
{
    game::ai::sectors::CAIDarkTribeSectorAI *owner = this->owner;
    const uint32_t player = owner->PlayerIndex();
    const uint32_t now = game::ai::CAIMain::GameTick();
    SAIOwnerIterator it;
    it.Begin(&owner->group, AI_DT_CHECK_BUCKET);

    if (FlaggedAreTen()) {
        if (static_cast<int32_t>(this->targets) > 0 && StartAttack(0, 1) != 0) {
            this->state = AI_DT_CHECK_STATE_WAIT_RETURN;
            return 1;
        }
        if (HasKindNode(1) != 0 && BucketsReady() != 0) {
            this->pos.x = owner->posX;
            this->pos.y = owner->posY;
            AI_DT_CHECK_ORIGINAL_TARGETS(this, 0);
            this->state = AI_DT_CHECK_STATE_RETURN;
            return 1;
        }
        if (this->targets == 0) {
            OrderMode(AI_DT_CHECK_MODE_NONE);
            return -1;
        }
        if (HasKindNode(1) == 0) {
            OrderMode(AI_DT_CHECK_MODE_BIG);
            return -1;
        }
    }

    /* the scan: the nodes of the mode, each counted */
    const uint32_t mode = (static_cast<int32_t>(this->targets) > 0) ? AI_DT_CHECK_MODE_BIG : AI_DT_CHECK_MODE_NONE;
    int32_t counter = 0;
    for (;;) {
        if (!it.Next())
            return counter;
        CAITaskForce *node = it.cur;
        while (((node->flags >> 4) & 0xFFu) != mode) {
            if (!it.Next())
                return counter;
            node = it.cur;
        }
        counter += 1;

        /* the node's first member position */
        uint32_t memberX = 0;
        int32_t memberY = 0;
        node->FirstMemberPosition(&memberX, &memberY);

        /* the flag: one draw, unless the node is of kind 2 or there are targets (the draw), see the file header */
        uint32_t flag = 1;
        if (node->state == AI_DT_CHECK_KIND_DRAWS || this->targets != 0) {
            const uint32_t draw = (AIRandom().Step() >> 16) & AI_DT_CHECK_DRAW_MASK;
            const uint32_t limit = draw + node->flagsStamp + AI_DT_CHECK_DRAW_BASE;
            flag = (limit < now) ? 1u : 0u;
        }

        /* the cell of the agent's position: its word gives the object, or the finder's cell search */
        const uint32_t width = static_cast<uint32_t>(GAME_VAR(int32_t, AI_DT_CHECK_WIDTH_GLOBAL));
        const uint32_t cell = width * this->pos.y + this->pos.x;
        const uint16_t word = GAME_VAR(uint16_t *, AI_DT_CHECK_WORD_TABLE_GLOBAL)[cell];
        bool direct = false;   /* the node is taken without the flag */
        bool viaFlag = false;  /* the node is taken when the flag is set */
        if (word == 0) {
            void *mgr = game::roles::settlers::CShamanRole::Manager();
            if (AI_DT_CHECK_FINDER_3(mgr, &this->pos.x, &this->pos.y, AI_DT_CHECK_FINDER_CELL_MODE) == 0)
                direct = true;
            else
                viaFlag = true;
        } else {
            void *obj = reinterpret_cast<void *const *>(AI_DT_CHECK_OBJECT_TABLE)[word];
            uint8_t *raw = static_cast<uint8_t *>(obj);
            if (obj == nullptr || raw[AI_DT_CHECK_OBJ_TYPE_OFFSET] != AI_DT_CHECK_OBJ_TYPE_VALUE) {
                viaFlag = true;
            } else {
                const uint32_t kind = ((uint32_t (CC_THISCALL *)(void *))VFUNC(obj, AI_DT_CHECK_KIND_SLOT))(obj);
                if (kind == AI_DT_CHECK_KIND_A || kind == AI_DT_CHECK_KIND_B) {
                    if (raw[AI_DT_CHECK_OBJ_BYTE_A] > raw[AI_DT_CHECK_OBJ_BYTE_B])
                        viaFlag = true;
                    else
                        direct = true;
                } else {
                    direct = true;
                }
            }
        }
        if (!direct && !(viaFlag && flag != 0))
            continue;

        /* the target search: the finder reads and writes the position (targetX, targetY), first the member's */
        uint32_t targetX = memberX;
        uint32_t targetY = static_cast<uint32_t>(memberY);
        bool found = false;
        void *mgr = game::roles::settlers::CShamanRole::Manager();
        const int32_t building = S4R_CBuildingLists_FirstObject(&game::buildings::CBuildingLists::Instance(),
                                                                static_cast<int>(player), AI_DT_CHECK_BUILDING_KIND);
        if (building != 0) {
            void *obj = reinterpret_cast<void *const *>(AI_DT_CHECK_OBJECT_TABLE)[building];
            uint8_t *raw = static_cast<uint8_t *>(obj);
            if ((*reinterpret_cast<const uint32_t *>(raw + AI_DT_CHECK_OBJ_FLAGS_OFFSET) & AI_DT_CHECK_OBJ_FLAG_BIT25) != 0) {
                void *role = *reinterpret_cast<void *const *>(raw + AI_DT_CHECK_OBJ_ROLE_OFFSET);
                const uint32_t score = S4R_CAIShaman_SubKindScore(role);
                if (score != 0 && AI_DT_CHECK_FINDER_2(mgr, &targetX, &targetY, score) != 0)
                    found = true;
            }
        }
        if (!found && AI_DT_CHECK_FINDER_1(mgr, player, AI_DT_CHECK_FINDER_MODE, &targetX, &targetY) != 0)
            found = true;
        if (!found) {
            /* the node's packed position (its object id) against the position of the search */
            const uint32_t objPos = node->objectId;
            targetX = objPos & 0xFFFFu;
            targetY = static_cast<uint32_t>(static_cast<int32_t>(objPos) >> 16);
            const int32_t dx = static_cast<int32_t>(targetX) - static_cast<int32_t>(memberX);
            const int32_t dy = static_cast<int32_t>(targetY) - memberY;
            if (S4R_AIMapCell_Distance_5080A0(dx, dy) > AI_DT_CHECK_NEAR_LIMIT) {
                if (AI_DT_CHECK_FINDER_1(mgr, player, AI_DT_CHECK_FINDER_MODE, &targetX, &targetY) != 0)
                    found = true;
            }
        }

        if (found) {
            const uint32_t packed = (targetY << 16) + targetX;
            const uint32_t order = (this->targets != 0) ? AI_DT_CHECK_MODE_BIG : AI_DT_CHECK_MODE_NONE;
            AI_NODE_ORDER(node, order, packed, 0);
            continue;
        }

        /* no target: the attack starts when there are targets and a kind-0 node, else the node goes home */
        const uint32_t ownerPacked = (static_cast<uint32_t>(owner->posY) << 16) + static_cast<uint32_t>(owner->posX);
        if (static_cast<int32_t>(this->targets) > 0 && HasKindNode(0) != 0) {
            StartAttack(0, 1);
            this->state = AI_DT_CHECK_STATE_WAIT_RETURN;
            counter -= 1;
            continue;
        }
        AI_NODE_ORDER(node, AI_DT_CHECK_ORDER_HOME, ownerPacked, 0);
        this->state = AI_DT_CHECK_STATE_RETURN;
        counter -= 1;
    }
    return counter;
}

} /* namespace game::ai::darktribe */

/* the hook thunk: the entry point keeps its name and calling convention and calls the member */
int32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Check(game::ai::darktribe::CAIAgentDarkTribeAttack *self)
{
    return self->Check();
}
