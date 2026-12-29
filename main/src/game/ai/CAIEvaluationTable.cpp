/*
 * CAIEvaluationTable.cpp - the per-player evaluation records of the AI; see CAIEvaluationTable.hpp.
 */
#include "game/simulation/CSettlers.hpp"
#include "game/statistics/CStatistic.hpp"
#include "s4.h"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "util/CTraceRing.hpp"
#include "game/ai/AILog.hpp"
#include "game/PlayerTeams.hpp"
#include "game/RaceKind.hpp"

namespace {

/* the trace formats of the evaluation, in the game's string table */
const char *EvalTickFormat() { return "==> Evaluation: AI_tick %u, seed 0x%08x, counter %u"; } /* '==> Evaluation: AI_tick %u, seed 0x%08x, counter %u' */
const char *EvalGoodsFormat() { return "CAIPlayerEvaluation(Goods): Player %i: %i %i %i %i"; } /* 'CAIPlayerEvaluation(Goods): Player %i: %i %i %i %i' */
const char *EvalMilUnitsFormat() { return "CAIPlayerEvaluation(MilUnits): Player %i: %i %i %i %i"; } /* 'CAIPlayerEvaluation(MilUnits): Player %i: %i %i %i %i' */
const char *EvalMilBuildingsFormat() { return "CAIPlayerEvaluation(MilBuildings): Player %i: %i %i"; } /* 'CAIPlayerEvaluation(MilBuildings): Player %i: %i %i' */
const char *EvalSettlerFormat() { return "SettlerEvals %i, Eval type %i number: %i"; } /* 'SettlerEvals %i, Eval type %i number: %i' */
const char *EvalSettlerExFormat() { return "SettlerEvalsEx %i, Eval type %i number: %i"; } /* 'SettlerEvalsEx %i, Eval type %i number: %i' */
const char *EvalFighterFormat() { return "FighterNumber %i, FighterValue %i, LeaderValue %i."; } /* 'FighterNumber %i, FighterValue %i, LeaderValue %i.' */
const char *EvalOfferedFormat() { return "OfferedSwordmen %i, OfferedBowmen %i, TotalSwordmen %i, TotalBowmen %i."; } /* 'OfferedSwordmen %i, OfferedBowmen %i, TotalSwordmen %i, TotalBowmen %i.' */
const char *EvalSpecialistsFormat() { return "SpecialistsNumber %i, LeadersNumber %i, PriestsNumber %i"; } /* 'SpecialistsNumber %i, LeadersNumber %i, PriestsNumber %i' */
const char *EvalFighterExFormat() { return "FighterNumberEx %i, FighterValueEx %i"; } /* 'FighterNumberEx %i, FighterValueEx %i' */

/* the player stride of the kind table at 0x72D744 */
constexpr uint32_t kKindStridePerPlayer = 67;

/* a row of the two settler tables (0x65EB88 and 0x65EC88): the kind to count, the eval type (0..7) and the weight; kind 0 ends */
struct KindTypeRow {
    uint32_t kind;
    uint32_t type;
    uint32_t weight;
};

/* a row of the military buildings table (0x65ECE0): the building kind and its weight; kind 0 ends */
struct KindWeightRow {
    uint32_t kind;
    uint32_t weight;
};

constexpr KindTypeRow kSettlerRows[21] = {
    {29, 3, 2}, {30, 3, 3}, {31, 3, 4}, {32, 4, 2}, {33, 4, 3},
    {34, 4, 4}, {35, 5, 3}, {36, 5, 4}, {37, 5, 5}, {38, 5, 3},
    {39, 5, 4}, {40, 5, 5}, {41, 5, 3}, {42, 5, 4}, {43, 5, 5},
    {44, 6, 10}, {45, 7, 0}, {61, 5, 3}, {62, 5, 4}, {63, 5, 5},
    {0, 0, 0},
};
constexpr KindTypeRow kSettlerRowsEx[7] = {
    {29, 1, 2}, {30, 1, 3}, {31, 1, 4}, {32, 2, 2}, {33, 2, 3},
    {34, 2, 4}, {0, 0, 0},
};
constexpr KindWeightRow kMilitaryBuildingRows[4] = {
    {46, 1}, {47, 2}, {48, 4}, {0, 0},
};

/* the statistic of the player and the kind (0x4B8F00 on the statistics object at 0x795938) */
uint32_t StatisticCount(uint32_t player, uint32_t kind)
{
    return game::statistics::CStatistic::Instance().KindCount(player, kind);
}

} /* namespace */

namespace game::ai {

/* 0x50A490 */
void CAIEvaluationTable::Entry::Reset()
{
    for (uint32_t &value : values)
        value = 0;
}

/* 0x50AA80 */
void CAIEvaluationTable::Reset()
{
    for (Entry &entry : entries)
        entry.Reset();
}

/* 0x50A4E0 (ret 4): the tick of the game (0x7D8950) goes into values[0]; one line with the tick, the random seed and the draw
   count (CGameType::Current() +0x2C and +0x30) goes into the second trace ring when it is on; then the three parts
   EvaluateGoods (0x50A5C0), EvaluateSettlers (0x50A690) and EvaluateMilBuildings (0x50A9B0) run with this entry and the player.
   The original reads the game type after the ring write; the same order here. */
void CAIEvaluationTable::Entry::Evaluate(uint32_t player)
{
    values[0] = CAIMain::GameTick();
    const uint32_t tick = values[0];
    const util::CRandom &random = game::CGameType::Current()->random;
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalTickFormat();
        e->a = tick;
        e->b = random.seed;
        e->c = random.counter;
    }
    EvaluateGoods(player);
    EvaluateSettlers(player);
    EvaluateMilBuildings(player);
}

/* 0x50A550 (thiscall, no arguments; ret 0): TraceTotals. The four lines of the totals, with the values read at call time. */
void CAIEvaluationTable::Entry::TraceTotals() const
{
    S4R_AILog("F-S/B/U/L, P: %5i, %5i, %5i, %5i, %5i", static_cast<int32_t>(values[8]), static_cast<int32_t>(values[9]),
              static_cast<int32_t>(values[10]), static_cast<int32_t>(values[11]), static_cast<int32_t>(values[12]));
    S4R_AILog("Units (Value):     %5i, %5i", static_cast<int32_t>(values[13]), static_cast<int32_t>(values[14]));
    S4R_AILog("Towers & castles:  %5i, %5i, %5i", static_cast<int32_t>(values[17]), static_cast<int32_t>(values[18]),
              static_cast<int32_t>(values[19]));
    S4R_AILog("Buildings (Value): %5i, %5i", static_cast<int32_t>(values[20]), static_cast<int32_t>(values[21]));
}

/* 0x50A5C0 (thiscall, one stack argument: the player; ret 4): the goods part. The race of the player (S4R_CPlayerManager_Race,
   0x508F80) picks the kind of values[3]: race 1 gives 5, race 2 gives 6, race 4 gives 0x26, any other race gives 0 and no
   statistic call. The trace line is written after values[5]; the ring write is skipped when the ring is off. */
void CAIEvaluationTable::Entry::EvaluateGoods(uint32_t player)
{
    const int32_t race = S4R_CPlayerManager_Race(player);
    values[1] = StatisticCount(player, 0x22);
    values[2] = StatisticCount(player, 8);
    bool hasKind = true;
    uint32_t kind = 0;
    if (game::IsRace(race, game::RaceKind::Vikings))
        kind = 5;
    else if (game::IsRace(race, game::RaceKind::Mayans))
        kind = 6;
    else if (game::IsRace(race, game::RaceKind::Trojans))
        kind = 0x26;
    else
        hasKind = false;
    values[3] = hasKind ? StatisticCount(player, kind) : 0;
    values[4] = values[2] + values[3] + values[1];
    values[5] = StatisticCount(player, 0x0E);
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalGoodsFormat();
        e->a = player;
        e->b = values[1];
        e->c = values[2];
        e->d = values[3];
        e->e = values[5];
    }
}

/* 0x50A690 (thiscall, one stack argument: the player; ret 4): the settlers and fighters part.
   arr[2t] is the number of eval type t and arr[2t + 1] its value (the local 0x1C..0x5B of the original, eight pairs).
   Table 1 (0x65EB88) and table 2 (0x65EC88) are rows {kind, type, weight} ended by kind 0. Table 1 counts the kind with
   PlayerKindCount (0x508EE0); table 2 reads the dword 0x72D744[kind + 67 * player]. Each row adds its count to the number of
   its type and count * weight to the value. Then values[6..16] are the sums named in the comments below, and the trace lines
   are written in this order: SettlerEvals (per row of table 1), SettlerEvalsEx (per row of table 2), FighterNumber,
   OfferedSwordmen, SpecialistsNumber, FighterNumberEx, MilUnits. The eval type index is used as the original uses it, so a
   type above 7 writes past the eight pairs, as the original does. */
void CAIEvaluationTable::Entry::EvaluateSettlers(uint32_t player)
{
    uint32_t arr[16] = {};
    auto num = [&arr](uint32_t t) -> uint32_t & { return arr[2 * t]; };
    auto val = [&arr](uint32_t t) -> uint32_t & { return arr[2 * t + 1]; };

    uint32_t counter = 0;
    for (const KindTypeRow *row = kSettlerRows; row->kind != 0; ++row, ++counter) {
        const uint32_t count = CAIMain::PlayerKindCount(player, row->kind);
        if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
            e->format = EvalSettlerFormat();
            e->a = counter;
            e->b = row->type;
            e->c = count;
        }
        num(row->type) += count;
        val(row->type) += row->weight * count;
    }

    const uint32_t kindBase = kKindStridePerPlayer * player;
    counter = 0;
    for (const KindTypeRow *row = kSettlerRowsEx; row->kind != 0; ++row, ++counter) {
        const uint32_t count = reinterpret_cast<const uint32_t *>(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0x12F4)))[row->kind + kindBase];
        if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
            e->format = EvalSettlerExFormat();
            e->a = counter;
            e->b = row->type;
            e->c = count;
        }
        num(row->type) += count;
        val(row->type) += row->weight * count;
    }

    /* the sums: n1..n7 are num(1..7), v1..v7 are val(1..7) */
    const uint32_t fighterNumber = num(3) + num(4) + num(5);      /* n3 + n4 + n5 */
    const uint32_t fighterValue = val(3) + val(4) + val(5);       /* v3 + v4 + v5 */
    const uint32_t leaderValue = val(6);                          /* v6 */
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalFighterFormat();
        e->a = fighterNumber;
        e->b = fighterValue;
        e->c = leaderValue;
    }

    values[6] = num(1);
    values[7] = num(2);
    values[8] = num(3);
    values[9] = num(4);
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalOfferedFormat();
        e->a = num(1);
        e->b = num(2);
        e->c = num(3);
        e->d = num(4);
    }

    values[10] = num(5);
    values[11] = num(6);
    values[12] = num(7);
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalSpecialistsFormat();
        e->a = num(5);
        e->b = num(6);
        e->c = num(7);
    }

    values[13] = fighterNumber + num(6) + num(7);                 /* n3 + n4 + n5 + n6 + n7 */
    values[14] = fighterValue + leaderValue;                      /* v3 + v4 + v5 + v6 */
    values[15] = num(1) + num(2) + num(5) + num(6) + num(7);      /* n1 + n2 + n5 + n6 + n7 */
    values[16] = val(1) + val(2) + val(5) + val(6);               /* v1 + v2 + v5 + v6 */
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalFighterExFormat();
        e->a = num(1) + num(2) + num(5);
        e->b = val(1) + val(2) + val(5);
    }
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalMilUnitsFormat();
        e->a = player;
        e->b = values[13];
        e->c = values[14];
        e->d = values[15];
        e->e = values[16];
    }
}

/* 0x50A9B0 (thiscall, one stack argument: the player; ret 4): the military buildings part. The three building counts of the
   kinds 0x2E, 0x2F and 0x30 are CBuildingLists::CountFor(player, kind, 2); the table at 0x65ECE0 gives rows {kind, weight},
   ended by kind 0: each row adds its count to the total and count * weight to the weighted sum. */
void CAIEvaluationTable::Entry::EvaluateMilBuildings(uint32_t player)
{
    values[17] = game::buildings::CBuildingLists::CountFor(player, 0x2E, 2);
    values[18] = game::buildings::CBuildingLists::CountFor(player, 0x2F, 2);
    values[19] = game::buildings::CBuildingLists::CountFor(player, 0x30, 2);

    uint32_t total = 0;
    uint32_t weighted = 0;
    for (const KindWeightRow *row = kMilitaryBuildingRows; row->kind != 0; ++row) {
        const uint32_t count = game::buildings::CBuildingLists::CountFor(player, row->kind, 2);
        total += count;
        weighted += row->weight * count;
    }
    values[20] = total;
    values[21] = weighted;

    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = EvalMilBuildingsFormat();
        e->a = player;
        e->b = total;
        e->c = weighted;
    }
}

/* 0x50AAA0 */
void CAIEvaluationTable::EvaluateAll()
{
    Reset();
    int count = game::PlayerTeams::HighestPlayer();
    for (int player = 1; player <= count; player++)
        entries[player].Evaluate(player);
}

void CC_THISCALL S4R_CAIEvaluationTable_EntryReset(CAIEvaluationTable::Entry *self) { self->Reset(); }
void CC_THISCALL S4R_CAIEvaluationTable_Reset(CAIEvaluationTable *self) { self->Reset(); }
void CC_THISCALL S4R_CAIEvaluationTable_EvaluateAll(CAIEvaluationTable *self) { self->EvaluateAll(); }

/* 0x50A4E0 (thiscall, one stack argument: the player; ret 4) */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_Evaluate_50A4E0(CAIEvaluationTable::Entry *self, uint32_t player)
{
    self->Evaluate(player);
    S4R_NO_TAIL_JUMP();
}

}

/* 0x50A550 (thiscall, no arguments; ret 0): thunk to Entry::TraceTotals */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_TraceTotals_50A550(const game::ai::CAIEvaluationTable::Entry *self)
{
    self->TraceTotals();
    S4R_NO_TAIL_JUMP();
}

/* 0x50A5C0 (thiscall, one stack argument: the player; ret 4): thunk to Entry::EvaluateGoods */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_EvaluateGoods_50A5C0(game::ai::CAIEvaluationTable::Entry *self, uint32_t player)
{
    self->EvaluateGoods(player);
    S4R_NO_TAIL_JUMP();
}

/* 0x50A690 (thiscall, one stack argument: the player; ret 4): thunk to Entry::EvaluateSettlers */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_EvaluateSettlers_50A690(game::ai::CAIEvaluationTable::Entry *self, uint32_t player)
{
    self->EvaluateSettlers(player);
    S4R_NO_TAIL_JUMP();
}

/* 0x50A9B0 (thiscall, one stack argument: the player; ret 4): thunk to Entry::EvaluateMilBuildings */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_EvaluateMilBuildings_50A9B0(game::ai::CAIEvaluationTable::Entry *self, uint32_t player)
{
    self->EvaluateMilBuildings(player);
    S4R_NO_TAIL_JUMP();
}
