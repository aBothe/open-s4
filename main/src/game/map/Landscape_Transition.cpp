/* game/map/Landscape_Transition.cpp - Landscape::TransitionStep (original 0x4A5080): the jump tables of the original, one
   per transition, written as switches. */
#include "game/map/Landscape.hpp"

namespace game::map {

namespace {

using engine::CellKind;

/* the four terrain kinds of a transition, in the order of their steps 0 to 3 */
struct TransitionKinds {
    CellKind kind[4];
};

/* transitions 0, 1, 2, 3 and 5 (4 has no kinds); the names say which ground the steps lead away from */
const TransitionKinds kSnowTransition   = {{CellKind::Snow, CellKind::SnowRocky, CellKind::RockLight, CellKind::Rock}};
const TransitionKinds kSwampTransition  = {{CellKind::Swamp, CellKind::SwampGrassy, CellKind::GrassDark, CellKind::Grass}};
const TransitionKinds kDesertTransition = {{CellKind::Desert, CellKind::DesertGrassy, CellKind::GrassDry, CellKind::Grass}};
const TransitionKinds kGrassTransition  = {{CellKind::Grass, CellKind::GrassDry, CellKind::DesertGrassy, CellKind::Desert}};
const TransitionKinds kMudTransition    = {{CellKind::Grass, CellKind::GrassMuddy, CellKind::MudDark, CellKind::Mud}};

int32_t StepOf(const TransitionKinds &transition, uint32_t kind)
{
    for (int32_t step = 0; step < Landscape::kNoTransitionStep; ++step) {
        if (static_cast<uint32_t>(transition.kind[step]) == kind)
            return step;
    }
    return Landscape::kNoTransitionStep;
}

} /* namespace */

int32_t Landscape::TransitionStep(uint32_t kind, uint32_t transition)
{
    switch (transition) {
    case 0: return StepOf(kSnowTransition, kind);
    case 1: return StepOf(kSwampTransition, kind);
    case 2: return StepOf(kDesertTransition, kind);
    case 3: return StepOf(kGrassTransition, kind);
    case 4: return 0;
    case 5: return StepOf(kMudTransition, kind);
    default: return kNoTransitionStep;
    }
}

} /* namespace game::map */

int32_t CC_CDECL S4R_Landscape_TransitionStep(uint32_t kind, uint32_t transition)
{
    const int32_t step = game::map::Landscape::TransitionStep(kind, transition);
    S4R_NO_TAIL_JUMP();
    return step;
}
