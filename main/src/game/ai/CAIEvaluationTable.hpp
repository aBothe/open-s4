/* game/ai/CAIEvaluationTable.hpp - the per-player evaluation records of the AI, the static object at 0x7D8978: 9 entries
   of 0x58 bytes, indexed by the player. No RTTI: the class name is a guess from its job. Rebuilt: the reset (0x50AA80, with
   the reset of one entry, 0x50A490), the reset plus first evaluation of every player (0x50AAA0), and the evaluation of one
   player (0x50A4E0) with its three parts (0x50A5C0 goods, 0x50A690 settlers and fighters, 0x50A9B0 military buildings). */
#ifndef S4R_CAIEVALUATIONTABLE_HPP
#define S4R_CAIEVALUATIONTABLE_HPP

#include "game/ai/AIEvaluationState.hpp"
#include "msvc6.h"

namespace game::ai {

class CAIEvaluationTable {
public:
    struct Entry {
        uint32_t values[22];  /* +0x00: the evaluation's results for one player (filled by 0x50A4E0 and its parts) */

        void Reset();  /* 0x50A490 (ret 0) */
        /* 0x50A4E0 (thiscall, one stack argument: the player index; ret 4): the evaluation of one player. values[0] becomes the game
         * tick (0x7D8950); one line goes to the second trace ring (format "==> Evaluation: AI_tick %u, seed 0x%08x, counter %u", the
         * tick, the game's random seed and draw count from CGameType::Current()); then the three parts below run. */
        void Evaluate(uint32_t player);
        /* 0x50A5C0 (thiscall, one stack argument: the player; ret 4): the goods part. values[1] and values[2] are the statistics
         * 0x22 and 0x08 of the player, values[3] the statistic of the race's kind (race 1: 5, race 2: 6, race 4: 0x26; else 0),
         * values[4] is values[1] + values[2] + values[3], values[5] the statistic 0x0E. One trace line (Goods). */
        void EvaluateGoods(uint32_t player);
        /* 0x50A690 (thiscall, one stack argument: the player; ret 4): the settlers and fighters part. Two tables of rows (kind, type,
         * weight) add a count per eval type; values[6..16] are the sums of those types. Four trace lines and one more. */
        void EvaluateSettlers(uint32_t player);
        /* 0x50A9B0 (thiscall, one stack argument: the player; ret 4): the military buildings part. values[17..19] are the building
         * counts of the kinds 0x2E, 0x2F and 0x30 (CountFor with mode 2); values[20] the total count and values[21] the weighted
         * sum over the table at 0x65ECE0 (rows of kind and weight, ended by kind 0). One trace line (MilBuildings). */
        void EvaluateMilBuildings(uint32_t player);
        /* 0x50A550 (thiscall, no arguments; ret 0): the totals trace. Four trace lines: values[8..12] (F-S/B/U/L, P), values[13..14]
         * (Units (Value)), values[17..19] (Towers & castles) and values[20..21] (Buildings (Value)). Printed with S4R_AILog. */
        void TraceTotals() const;
    };

    static constexpr int kEntryCount = 9;

    Entry entries[kEntryCount];

    static CAIEvaluationTable &Instance() { return reinterpret_cast<CAIEvaluationTable &>(AIEvaluationState::Instance().evaluation); }

    void Reset();        /* 0x50AA80 (ret 0) */
    void EvaluateAll();  /* 0x50AAA0 (ret 0): Reset, then the evaluation of the players 1..count */
    /* 0x50AAD0 (thiscall, no arguments; ret 0): for the players 1..HighestPlayer: one empty trace line, the header "Player %i
       evaluation...", then the entry's TraceTotals. Entry p is read at entries[p]: no check of the count against kEntryCount, as
       the original. */
    void TraceAllTotals() const;
};

static_assert(sizeof(CAIEvaluationTable::Entry) == 0x58, "CAIEvaluationTable::Entry layout");
static_assert(sizeof(CAIEvaluationTable) == 9 * 0x58, "CAIEvaluationTable layout");

/* hook entry points (CAIEvaluationTable.cpp) */
void CC_THISCALL S4R_CAIEvaluationTable_EntryReset(CAIEvaluationTable::Entry *self);  /* 0x50A490 */
void CC_THISCALL S4R_CAIEvaluationTable_Reset(CAIEvaluationTable *self);              /* 0x50AA80 */
void CC_THISCALL S4R_CAIEvaluationTable_EvaluateAll(CAIEvaluationTable *self);        /* 0x50AAA0 */
void CC_THISCALL S4R_CAIEvaluationTable_TraceAllTotals_50AAD0(const CAIEvaluationTable *self); /* 0x50AAD0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_Evaluate_50A4E0(CAIEvaluationTable::Entry *self, uint32_t player); /* 0x50A4E0 (thiscall, ret 4) */

}

void CC_CDECL S4R_CAIEvaluationTable_EvaluateAllGlobal_50AF70(void); /* 0x50AF70 (cdecl, ret 0): EvaluateAll of the object at 0x7D8978 */

/* hook entry points of the three parts: file scope, thiscall on the entry with the player; ret 4 (CAIEvaluationTable.cpp) */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_EvaluateGoods_50A5C0(game::ai::CAIEvaluationTable::Entry *self, uint32_t player);      /* 0x50A5C0 */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_EvaluateSettlers_50A690(game::ai::CAIEvaluationTable::Entry *self, uint32_t player);   /* 0x50A690 */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_EvaluateMilBuildings_50A9B0(game::ai::CAIEvaluationTable::Entry *self, uint32_t player); /* 0x50A9B0 */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_TraceTotals_50A550(const game::ai::CAIEvaluationTable::Entry *self);                    /* 0x50A550 (thiscall, ret 0) */

#endif
