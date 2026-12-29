/**
 * @file CAITaskForceDerived.cpp
 * @brief CAITaskForceDerived (namespace game::ai::taskforce): the derived task force base (the priests' base)
 * @details
 *   Assign (0x516D20, slot 8): the restart for a kind. TimedRetarget (0x516DD0, slot 10): before nextTime60 it runs RunSubState;
 *   otherwise it builds the candidate kinds from the owner's player record, walks the child list with 0x51D380, asks Pick (slot 12)
 *   and Search (slot 13), and on success calls SendResult (0x5081A0) and draws the next time (0..31).
 *   The searches (KindSearch, NearestObject, RandomSpot, TypeSearch) and the Pick helpers below are the families' bodies.
 */
#include "game/simulation/CObjectList.hpp"
#include "game/ai/CAIMain.hpp"
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIRandomTable.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/config/CAIConfigInt.hpp"
#include "game/map/CellIndex.hpp"
#include "game/CPlayerManager.hpp"
#include "TestSwitches.hpp"

namespace game::ai::taskforce {

namespace {
/* the player record P of an owner p at 0x805F50 + p * 0x17C (AIPlayerRecordSlot): its candidate gate at +0x20, the kind
   mask at +0x24 and the parameter at +0x28 */
constexpr uint32_t kRecordGate = 0x20;
constexpr uint32_t kRecordKinds = 0x24;
constexpr uint32_t kRecordParam = 0x28;
/* the radius that 0x51D380 counts the objects in */
constexpr uint32_t kCountRadius = 0x14;
/* the clock delays: no candidate waits 0x1E ticks; a success waits 0x2D plus a random 0..31 */
constexpr uint32_t kNoCandidateDelay = 0x1E;
constexpr uint32_t kSuccessDelay = 0x2D;
} /* namespace */

/* 0x516D20 (slot 8, thiscall, three stack arguments, ret 0xC; returns a bool): (re)start the task force for kind.
   Returns true for kind 0 and 6, false for any other kind. */
bool CAITaskForceDerived::Assign(uint32_t kind, uint32_t b, uint32_t c)
{
    SetObjectFlags(kind, b, c);
    SetCurrent(-1);
    subState = 0;
    resumeSubState = 0;
    if (state != 1) {
        state = 1;
        stateStamp = game::ai::CAIMain::GameTick();
    }
    stateCountdown = 0;
    nextTime60 = 0;
    if (kind == 0)
        return true;
    if (kind != 6)
        return false;
    resumeSubState = 0;
    subState = 0x6A;
    if (state != 7) {
        state = 7;
        stateStamp = game::ai::CAIMain::GameTick();
    }
    return true;
}

/* 0x516DD0 (slot 10): the derived families' step is the timed retarget */
void CAITaskForceDerived::StepState()
{
    TimedRetarget();
}

/* 0x5081A0 (cdecl, three stack arguments; ret 0): SendResult (see the header). */
void CAITaskForceDerived::SendResult(uint32_t id, int32_t a, int32_t b)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr)
        return;
    if (object->kind != game::simulation::ObjectKind::Settler)
        return;
    if (!object->HasFlag(game::simulation::ObjectFlags::Bit25))
        return;
    if (object->type != 0x2D)
        return;
    uint32_t record[9] = {};
    auto *event = ::new (static_cast<void *>(record)) game::tasks::CEntityEvent;
    event->event = 3;
    event->type = static_cast<int32_t>(a);
    event->data0 = static_cast<int32_t>(object->Player());
    event->data1 = 0;
    event->data2 = static_cast<int32_t>(b);
    record[8] = 0;
    object->CallPostEvent(record); /* slot 20 (PostEvent); the old cast dropped the answer too */
}

/* 0x516DD0: the candidate loop of the timed retarget. The clock is read once; the candidate loop runs over the child list. */
void CAITaskForceDerived::TimedRetarget()
{
    const uint32_t now = game::ai::CAIMain::GameTick();
    if (now < nextTime60) {
        RunSubState();
        return;
    }
    /* the owner is the low nibble of flags; its player record gives the kinds that are candidates */
    const uint32_t owner = flags & 0xF;
    uint8_t *record = reinterpret_cast<uint8_t *>(AIPlayerRecordSlot(owner));
    int32_t mask = 0;
    if (*reinterpret_cast<const uint32_t *>(record + kRecordGate) == 0) {
        const uint32_t kinds = *reinterpret_cast<const uint32_t *>(record + kRecordKinds);
        const uint32_t param = *reinterpret_cast<const uint32_t *>(record + kRecordParam);
        for (uint32_t bit = 0; bit < 8; ++bit) {
            if (kinds & (1u << bit)) {
                if (game::ai::S4R_AIRandomTable_Lookup_4B7280(static_cast<int32_t>(owner), static_cast<int32_t>(bit),
                                                              static_cast<int32_t>(param))) {
                    mask |= static_cast<int32_t>(1u << bit);
                }
            }
        }
    }
    /* the candidate loop over the child list: each member is an object id; its position goes to 0x51D380, the member's kind
       test is Pick (slot 12), and Search (slot 13) is asked with the answer, the position and 0 */
    CAITaskForceMember *child = childHead;
    while (child != nullptr) {
        const uint32_t id = child->id;
        const uint32_t nibble = flags & 0xF;
        const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(object->pos));
        const uint32_t x = packed & 0xFFFF;
        const int32_t y = static_cast<int32_t>(packed) >> 16;
        CAINearbyCounts counts;
        CAINearbyCounts::Fill(&counts, x, static_cast<uint32_t>(y), kCountRadius, nibble);
        const int32_t first = Pick(counts, static_cast<uint32_t>(mask));
        if (first >= 0) {
            const int32_t second = Search(first, static_cast<int32_t>(x), y, 0);
            if (second >= 0) {
                SendResult(id, first, second);
                /* the random step (the AI generator, its draw is the upper 16 bits of the new seed), low five bits */
                const uint32_t draw = AIRandom().Next() & 0x1F;
                nextTime60 = now + kSuccessDelay + draw;
                RunSubState();
                return;
            }
        }
        child = child->next;
    }
    /* no candidate */
    nextTime60 = now + kNoCandidateDelay;
    RunSubState();
}

int32_t CAITaskForceDerived::KindSearch(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    const uint32_t flags = this->flags & 0xFu;
    if (type == 4) {
        const int32_t mask = static_cast<int32_t>((1u << flags) >> 1);
        const int32_t found = S4R_AIMapCell_Search_51CAE0(startX, startY, 0xF, 0x24, mask);
        if (found > 0)
            return found;
        return S4R_AIMapCell_SearchShiftedBit_51D180(startX, startY, 0x14, static_cast<int32_t>(flags));
    }
    if (type == 5 || type == 6)
        return S4R_AIMapCell_SearchTable807724_51D150(startX, startY, 0x14, static_cast<int32_t>(flags));
    return -1;
}

int32_t CAITaskForceDerived::NearestObject(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    const uint32_t flags = this->flags & 0xFu;
    if (type == 4) {
        const int32_t mask = static_cast<int32_t>((1u << flags) >> 1);
        int32_t out[2] = {0, 0};
        S4R_AIMapCell_NearestSameCount_51DA40(out, startX, startY, 0x14, static_cast<uint32_t>(mask));
        if (out[0] == 0)
            return -1;
        return static_cast<int>(game::simulation::CObjectList::Instance()[out[0]]->pos);
    }
    if (type == 6)
        return S4R_AIMapCell_SearchTable807724_51D150(startX, startY, 0x14, static_cast<int32_t>(flags));
    return -1;
}

int32_t CAITaskForceDerived::RandomSpot(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    if (type == 4) {
        const int32_t span = static_cast<int32_t>(game::map::CellStride()) - 0x20;
        if (span <= 0)
            return -1;
        for (int32_t tries = 0; tries < 5; ++tries) {
            const uint32_t sx = AIRandom().Step();
            int32_t x = static_cast<int32_t>((sx >> 16) % static_cast<uint32_t>(span)) + 0x10;
            const uint32_t sy = AIRandom().Step();
            int32_t y = static_cast<int32_t>((sy >> 16) % static_cast<uint32_t>(span)) + 0x10;
            if (S4R_AIMapCell_FindUnflaggedOffset_509370(&x, &y) >= 0)
                return static_cast<int32_t>(static_cast<uint32_t>(y) << 16) + x;
        }
        return -1;
    }
    const uint32_t flags = this->flags & 0xFu;
    if (type == 5)
        return S4R_AIMapCell_SearchTable807724_Radius8_51D0F0(startX, startY, 0x14, static_cast<int32_t>(flags));
    if (type == 6)
        return S4R_AIMapCell_SearchShiftedBit_51D180(startX, startY, 0x14, static_cast<int32_t>(flags));
    return -1;
}

int32_t CAITaskForceDerived::TypeSearch(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    const uint32_t flags = this->flags & 0xFu;
    if (type == 4 || type == 6)
        return S4R_AIMapCell_SearchTable807724_51D150(startX, startY, 0x14, static_cast<int32_t>(flags));
    if (type == 5)
        return S4R_AIMapCell_SearchShiftedBit_51D180(startX, startY, 0x14, static_cast<int32_t>(flags));
    if (type == 7) {
        const uint32_t mask = game::ai::AIMaskTables::SearchMasks()[flags];
        int32_t out[2] = {0, 0};
        if (S4R_AIMapCell_NearestSameCount_51DA40(out, startX, startY, 0x14, mask) == 0)
            return -1;
        return static_cast<int32_t>(S4R_AIObjectTable_Dword4C_508AB0(static_cast<uint32_t>(out[0])));
    }
    return -1;
}

} /* namespace game::ai::taskforce */

/* 0x5170A0 (cdecl, plain ret): weighted pick among count entries. Positive weights are summed into prefix sums (a weight
 * <= 0 adds nothing but its prefix is still stored). Returns -1 when count <= 0 or the total is 0; otherwise draws one value
 * from the AI generator (Step() >> 16, taken modulo the total) and returns values[i] for the first i whose prefix sum is
 * greater than the draw. The original keeps the prefix sums on the stack; the port uses a fixed array, and its only caller
 * passes count 4. */
int32_t CC_CDECL S4R_AIWeightedPick_5170A0(const int32_t *values, const int32_t *weights, int32_t count)
{
    if (count <= 0 || count > 4)
        return -1;
    uint32_t prefix[4] = {0, 0, 0, 0};
    uint32_t total = 0;
    for (int32_t i = 0; i < count; ++i) {
        if (weights[i] > 0)
            total += static_cast<uint32_t>(weights[i]);
        prefix[i] = total;
    }
    if (total == 0)
        return -1;
    const uint32_t draw = (AIRandom().Step() >> 16) % total;
    int32_t i = 0;
    while (i + 1 < count && prefix[i] <= draw)
        ++i;
    return values[i];
}

/* 0x517000 (cdecl, plain ret, eight arguments): builds two four-entry arrays and returns the weighted pick between them.
 * Values are {idx0, idx1, idx2, -1}. Weights are {w0, w1, w2, w3}, where w0, w1 and w2 count only when bit idx0, idx1 or
 * idx2 is set in mask (the shift count is taken modulo 32, as the x86 shl does). w3 is used as it is. */
int32_t CC_CDECL S4R_CAITaskForceDerived_PickFromFour_517000(int32_t idx0, int32_t w0, int32_t idx1, int32_t w1, int32_t idx2, int32_t w2, int32_t w3, uint32_t mask)
{
    const int32_t weights[4] = {
        (mask & (1u << (static_cast<uint32_t>(idx0) & 31u))) ? w0 : 0,
        (mask & (1u << (static_cast<uint32_t>(idx1) & 31u))) ? w1 : 0,
        (mask & (1u << (static_cast<uint32_t>(idx2) & 31u))) ? w2 : 0,
        w3,
    };
    const int32_t values[4] = {idx0, idx1, idx2, -1};
    return S4R_AIWeightedPick_5170A0(values, weights, 4);
}

namespace {

/* the roll threshold of the flag 0x80 gate (0x8072C8, a percentage; the names of the weight tables are from their callers:
   the priests' candidate rolls, indexed by the candidate kind; the fourth entry has no kind index) */
const uint32_t &RollThresholdPercent() { return reinterpret_cast<const uint32_t &>(::game::ai::config::CAIConfigInt::VikingMilitarySpellThorsHammerVar().m_value); }
const int32_t &VikingWeightKind4() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceDefenceVar().m_value; }
const int32_t &VikingWeightKind5() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceAttackVar().m_value; }
const int32_t &VikingWeightKind6() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceSoldierVar().m_value; }
const int32_t &VikingWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceNoneVar().m_value; }
const int32_t &RomanWeightKind4() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceDefenceVar().m_value; }
const int32_t &RomanWeightKind5() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceAttackVar().m_value; }
const int32_t &RomanWeightKind6() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceSoldierVar().m_value; }
const int32_t &RomanWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceNoneVar().m_value; }
const int32_t &MayaWeightKind4() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceDefenceVar().m_value; }
const int32_t &MayaWeightKind5() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceAttackVar().m_value; }
const int32_t &MayaWeightKind6() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceSoldierVar().m_value; }
const int32_t &MayaWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceNoneVar().m_value; }
const int32_t &TrojanWeightKind4() { return ::game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceDefenceVar().m_value; }
const int32_t &TrojanWeightKind6() { return ::game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceSoldierVar().m_value; }
const int32_t &TrojanWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceNoneVar().m_value; }

/* the case index of a task force kind: the dword at 0x5F75C0 + 4 * kind (a table of the original's .rdata) */

} /* namespace */

/* 0x5171B0 (stdcall, ret 8; vtable slot 0 of the derived task forces): the candidate roll (slot 12 of the Viking priests; `this` is not read). counts = the
 * first stack argument, flags = the second. Three gates, each with one draw from the AI generator:
 *  - flags bit 0x80: a draw r16 = Step() >> 16 must reach the threshold ((0x8072C8 << 16) / 100, computed as the original
 *    does with a 64-bit multiply by 0x51EB851F), otherwise the result is 7;
 *  - counts.enemy (count) must be positive; when it is below 5, a draw must be below count * 13107, otherwise -1;
 *  - counts.allied, when below 10 (signed), takes a draw that clears flags bit 0x20 when the draw is at least c * 0x1999.
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000
 * with indices 4, 5 and 6, weights from 0x807298, 0x807378, 0x8072A8 and the fourth from 0x807288, and mask = flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_5171B0(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t ebx = flags;
    if (ebx & 0x80u) {
        const uint32_t seed = rng.Step();
        const uint32_t v = RollThresholdPercent();
        const uint32_t hi = static_cast<uint32_t>((static_cast<uint64_t>(0x51EB851Fu) * static_cast<uint32_t>(v << 16)) >> 32);
        if ((seed >> 16) < (hi >> 5))
            return 7;
    }
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t c = counts.allied;
    if (c < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(c) * 0x1999u)
            ebx &= ~0x20u;
    }
    if ((ebx & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, VikingWeightKind4(), 5, VikingWeightKind5(), 6,
        VikingWeightKind6(), VikingWeightFourthEntry(), ebx);
}

/* 0x516F40 (stdcall, ret 8; slot 12 of the Roman priests): the candidate roll without the 0x80 gate of 0x5171B0. counts =
 * the first stack argument, flags = the second. Gates: counts.enemy (count) must be positive, and below 5 a draw must be under
 * count * 13107; counts.allied, when below 10 (signed), takes a draw that clears flags bit 0x10 when the draw is at least c * 0x1999.
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000 with
 * indices 4, 5 and 6, weights from 0x8072E8, 0x8072D8, 0x807358 and the fourth from 0x8072F8, and mask = flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_516F40(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t mask = flags;
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t c = counts.allied;
    if (c < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(c) * 0x1999u)
            mask &= ~0x10u;
    }
    if ((mask & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, RomanWeightKind4(), 5, RomanWeightKind5(), 6,
        RomanWeightKind6(), RomanWeightFourthEntry(), mask);
}

/* 0x517380 (stdcall, ret 8; slot 12 of the Maya priests): a candidate roll with three
 * gates on counts.enemy (count) must be positive; below 5 a draw must be under count * 13107. enemyNibble3, when below 10
 * (signed), takes a draw that clears flags bit 0x20 when the draw is at least v * 0x1999. allied: at 10 or more nothing;
 * below 5 flags bit 0x40 is cleared; from 5 to 9 a draw clears bit 0x40 when it is at least c * 13107 - 65535 (32-bit).
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000
 * with indices 4, 5 and 6, weights from 0x807318, 0x807338, 0x807308 and the fourth from 0x807328, and mask = the flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517380(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t mask = flags;
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t v = counts.enemyNibble3;
    if (v < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(v) * 0x1999u)
            mask &= ~0x20u;
    }
    const int32_t c = counts.allied;
    if (c < 10) {
        if (c < 5) {
            mask &= ~0x40u;
        } else {
            const uint32_t seed = rng.Step();
            if ((seed >> 16) >= static_cast<uint32_t>(c) * 13107u - 65535u)
                mask &= ~0x40u;
        }
    }
    if ((mask & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, MayaWeightKind4(), 5, MayaWeightKind5(), 6,
        MayaWeightKind6(), MayaWeightFourthEntry(), mask);
}

/* 0x517580 (stdcall, ret 8; slot 12 of the Trojan priests): a candidate roll. counts.enemy
 * (count) must be positive; below 5 a draw must be under count * 13107. When counts.enemyNibble3 equals count, flags bit 0x10 is
 * cleared. When count is below 10, a draw clears flags bit 0x40 when it is at least count * 13107 - 65535 (32-bit).
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000
 * with indices 4, 6 and 5, weights from 0x807348, 0x807368, the constant 0 and the fourth from 0x8072B8, and mask = flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517580(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t mask = flags;
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t v = counts.enemyNibble3;
    if (count == v)
        mask &= ~0x10u;
    if (count < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u - 65535u)
            mask &= ~0x40u;
    }
    if ((mask & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, TrojanWeightKind4(), 6, TrojanWeightKind6(), 5, 0,
        TrojanWeightFourthEntry(), mask);
}

/* 0x516D20 (slot 8, thiscall, three stack arguments, ret 0xC; returns a bool) */
uint8_t CC_THISCALL S4R_CAITaskForceDerived_Slot8(game::ai::taskforce::CAITaskForceDerived *self, uint32_t kind, uint32_t b, uint32_t c)
{
    const bool r = self->Assign(kind, b, c);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x5081A0: thunk to CAITaskForceDerived::SendResult (cdecl, three stack arguments; ret 0) */
void CC_CDECL S4R_CAITaskForceDerived_SendResult(uint32_t id, int32_t a, int32_t b) {
    game::ai::taskforce::CAITaskForceDerived::SendResult(id, a, b);
    /* not a tail call: a jump at the end would hide this plain ret from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CAITaskForceDerived_TimedRetarget_516DD0(game::ai::taskforce::CAITaskForceDerived *self) {
    self->TimedRetarget();
    /* not a tail call: a jump at the end would hide this slot's plain ret from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

int32_t CC_THISCALL S4R_CAITaskForceDerived_KindSearch_517120(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    const int32_t r = self->KindSearch(type, startX, startY, unusedArg);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_THISCALL S4R_CAITaskForceDerived_NearestObject_517650(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    const int32_t r = self->NearestObject(type, startX, startY, unusedArg);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_THISCALL S4R_CAITaskForceDerived_RandomSpot_517490(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    const int32_t r = self->RandomSpot(type, startX, startY, unusedArg);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_THISCALL S4R_CAITaskForceDerived_TypeSearch_5172B0(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    const int32_t r = self->TypeSearch(type, startX, startY, unusedArg);
    S4R_NO_TAIL_JUMP();
    return r;
}
