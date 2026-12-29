/* game/ai/taskforce/CAITaskForce_Sweep8.cpp - part of CAITaskForce (sweep slice 8): the subtype label getter at 0x5149C0.
 * Namespace game::ai::taskforce. */
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

/* the eight label strings (0x65FE60 of the original; "-", "R", "S-R", "S-MH", "S-SM", "S-D", "S-A", "S-E"), indexed by subtype. */
static constexpr const char *kSubtypeLabels[8] = {"-   ", "R   ", "S-R", "S-MH", "S-SM", "S-D ", "S-A ", "S-E "};

/* 0x5149C0 (thiscall, no arguments, ret 0; returns the label pointer in eax): kSubtypeLabels[subtype], subtype at +0x08. */
const char *CAITaskForce::SubtypeLabel() const
{
    return kSubtypeLabels[subtype];
}

} /* namespace game::ai::taskforce */

/* hook entry point of 0x5149C0 (thiscall, no arguments; ret 0; returns the label in eax). */
const char *CC_THISCALL S4R_CAITaskForce_SubtypeLabel_Sweep8(game::ai::taskforce::CAITaskForce *self)
{
    const char *label = self->SubtypeLabel();
    S4R_NO_TAIL_JUMP();
    return label;
}
