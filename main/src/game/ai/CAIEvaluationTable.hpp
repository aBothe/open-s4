/* game/ai/CAIEvaluationTable.hpp - the per-player evaluation records of the AI, the static object at 0x7D8978: 9 entries
   of 0x58 bytes, indexed by the player. No RTTI: the class name is a guess from its job. Rebuilt: the reset (0x50AA80, with
   the reset of one entry, 0x50A490) and the reset plus first evaluation of every player (0x50AAA0). The evaluation of one
   player (0x50A4E0) stays original. */
#ifndef S4R_CAIEVALUATIONTABLE_HPP
#define S4R_CAIEVALUATIONTABLE_HPP

#include "msvc6.h"

namespace game::ai {

class CAIEvaluationTable {
public:
    struct Entry {
        uint32_t values[22];  /* +0x00: the evaluation's results for one player (filled by 0x50A4E0) */

        void Reset();  /* 0x50A490 (ret 0) */
    };

    static constexpr int kEntryCount = 9;

    Entry entries[kEntryCount];

    static CAIEvaluationTable &Instance() { return *reinterpret_cast<CAIEvaluationTable *>(0x007D8978); }

    void Reset();        /* 0x50AA80 (ret 0) */
    void EvaluateAll();  /* 0x50AAA0 (ret 0): Reset, then the evaluation of the players 1..count */
};

static_assert(sizeof(CAIEvaluationTable::Entry) == 0x58, "CAIEvaluationTable::Entry layout");
static_assert(sizeof(CAIEvaluationTable) == 9 * 0x58, "CAIEvaluationTable layout");

/* hook entry points (CAIEvaluationTable.cpp) */
void CC_THISCALL S4R_CAIEvaluationTable_EntryReset(CAIEvaluationTable::Entry *self);  /* 0x50A490 */
void CC_THISCALL S4R_CAIEvaluationTable_Reset(CAIEvaluationTable *self);              /* 0x50AA80 */
void CC_THISCALL S4R_CAIEvaluationTable_EvaluateAll(CAIEvaluationTable *self);        /* 0x50AAA0 */

}

#endif
