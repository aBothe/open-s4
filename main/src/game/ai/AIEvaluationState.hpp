/* game/ai/AIEvaluationState.hpp - the evaluation table (CAIEvaluationTable, 0x7D8978) and the area table (CAIAreaTable,
 * 0x7D8C90) in one block: an evaluation entry read past the last player runs on into the area table, as in the original. */
#ifndef S4R_GAME_AI_AIEVALUATIONSTATE_HPP
#define S4R_GAME_AI_AIEVALUATIONSTATE_HPP

#include <stdint.h>

namespace game::ai {

struct AIEvaluationState {
    uint8_t evaluation[9 * 0x58];
    uint8_t area[0x304];

    static AIEvaluationState &Instance() { alignas(4) static AIEvaluationState state{}; return state; }
};

static_assert(sizeof(AIEvaluationState) == 0x61C, "AIEvaluationState size");

} // namespace game::ai

#endif
