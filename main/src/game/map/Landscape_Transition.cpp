/* game/map/Landscape_Transition.cpp - Landscape::TransitionStep (original 0x4A5080): the jump tables of the original, one
   per transition, written as switches. Landscape::SpreadTransition (original 0x4A4EF0) spreads a transition over the cells
   around a position and calls the building site, the deco pool and the goal finder. */
#include "game/CellOffsetTable.hpp"
#include "game/RingStepTable.hpp"
#include "game/CDarkTribe.hpp"
#include "game/map/HexOffset.hpp"
#include "game/map/Landscape.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/GoalFinder.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/simulation/CDecoObjects.hpp"

namespace game::map {

namespace {

using engine::CellKind;

/* the addresses of the spread (S4_Main.exe image) */
/* the value of SetCellKindAndTile per level + 5 * transition (0x650144 of the original) */
constexpr int32_t kSpreadValues[30] = {
    128, 129, 35, 32, 0,
    80, 81, 21, 16, 0,
    64, 65, 20, 16, 0,
    16, 20, 65, 64, 0,
    0, 0, 0, 0, 0,
    16, 23, 145, 144, 0,
};
const uint32_t kNeighbourCount = 6u;
const int32_t kScanLevel = 3;                            /* the level at which the offset scan runs */
const int32_t kLowestSpreadLevel = 1;
const uint32_t kGoalFinderTransition = 4u;               /* transition 4 calls the goal finder instead of setting the tile */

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

/* 0x4A4EF0 (cdecl, four stack arguments; ret 0; eax result; the name is a guess). The eax result is the first value that is
   known on the exit: the level (no scan, or level outside 1..3), 1 (a neighbour's step was 4 and the level is 1..3), the centre
   step (at least the level), or the last recursive call. A recursive call comes last on the other paths. */
int32_t Landscape::SpreadTransition(int32_t x, int32_t y, int32_t level, int32_t transition)
{
    const Landscape landscape = Get();
    const uint32_t width = static_cast<uint32_t>(landscape.Size());
    bool foundStepFour = false;                          /* a neighbour in the map had TransitionStep 4 */
    if (level == kScanLevel) {
        const int32_t lastIndex = *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x12u));
        for (int32_t index = 0; index <= lastIndex; ++index) {
            const int32_t offsetX = game::CellOffsetTable::StepDx(static_cast<uint32_t>(index));
            const int32_t offsetY = game::CellOffsetTable::StepDy(static_cast<uint32_t>(index));
            const uint32_t tileX = static_cast<uint32_t>(x + offsetX);
            const uint32_t tileY = static_cast<uint32_t>(y + offsetY);
            if (tileX >= width || tileY >= width)
                continue;
            if (foundStepFour)
                break;
            const uint32_t cell = tileY * width + tileX;
            if (TransitionStep(static_cast<uint32_t>(landscape.KindAt(cell)), static_cast<uint32_t>(transition)) == kNoTransitionStep)
                foundStepFour = true;
        }
    }
    if (level < kLowestSpreadLevel || level > kScanLevel)
        return level;
    if (foundStepFour)
        return 1;

    const uint32_t centreCell = static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x);
    const int32_t centreStep = TransitionStep(static_cast<uint32_t>(landscape.KindAt(centreCell)), static_cast<uint32_t>(transition));
    if (centreStep >= level)
        return centreStep;

    if (static_cast<uint32_t>(transition) == kGoalFinderTransition) {
        /* the goal finder's slot 4 (listing: call [eax+0x10]) */
        game::GoalFinder::Current()->CallSlot4(x, y, 1);
    } else {
        const uint32_t valueIndex = static_cast<uint32_t>(level) + 5u * static_cast<uint32_t>(transition);
        const int32_t value = kSpreadValues[valueIndex];
        game::roles::buildings::CBuildingSiteRole::SetCellKindAndTile(x, y, value);
        game::simulation::CDecoObjects::Instance().RemoveCellObject(x, y, 0u);
        engine::IGfxEngine::Current()->UpdateWorldPosition(x, y);
    }

    int32_t result = level;
    for (uint32_t neighbour = 0; neighbour < kNeighbourCount; ++neighbour) {
        const HexOffset &step = HexOffset::Neighbours()[neighbour];
        result = SpreadTransition(x + step.dx, y + step.dy, level - 1, transition);
    }
    return result;
}

} /* namespace game::map */

int32_t CC_CDECL S4R_Landscape_TransitionStep(uint32_t kind, uint32_t transition)
{
    const int32_t step = game::map::Landscape::TransitionStep(kind, transition);
    S4R_NO_TAIL_JUMP();
    return step;
}

int32_t CC_CDECL S4R_Landscape_SpreadTransition(int32_t x, int32_t y, int32_t level, int32_t transition)
{
    const int32_t result = game::map::Landscape::SpreadTransition(x, y, level, transition);
    S4R_NO_TAIL_JUMP();
    return result;
}
