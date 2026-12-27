/* game/map/Landscape_Transition.cpp - Landscape::TransitionStep (original 0x4A5080): the jump tables of the original, one
   per transition, written as switches. Landscape::SpreadTransition (original 0x4A4EF0) spreads a transition over the cells
   around a position and calls the building site, the deco pool and the goal finder. */
#include "game/map/Landscape.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/GoalFinder.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/simulation/CDecoObjects.hpp"

namespace game::map {

namespace {

using engine::CellKind;

/* the addresses of the spread (S4_Main.exe image) */
const uint32_t kScanLastIndexAddress = 0x0066E5CAu;      /* word: the last index of the scan offsets, inclusive */
const uint32_t kScanOffsetsAddress = 0x0066E6ECu;        /* 4 bytes per index: signed dx at +0, dy at +1 */
const uint32_t kNeighbourOffsetsAddress = 0x005F7F68u;   /* six int32 pairs (dx, dy), 8 bytes each */
const uint32_t kSpreadValueTableAddress = 0x00650144u;   /* int32 per level + 5 * transition: the value of SetCellKindAndTile */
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
        const int32_t lastIndex = *reinterpret_cast<const uint16_t *>(kScanLastIndexAddress);
        for (int32_t index = 0; index <= lastIndex; ++index) {
            const int32_t offsetX = *reinterpret_cast<const int8_t *>(kScanOffsetsAddress + 4u * static_cast<uint32_t>(index));
            const int32_t offsetY = *reinterpret_cast<const int8_t *>(kScanOffsetsAddress + 4u * static_cast<uint32_t>(index) + 1u);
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
        /* the goal finder's slot 4 (listing: call [eax+0x10]); GoalFinder.hpp names slot 3 for another use, see the report */
        void *goalFinder = game::GoalFinder::Current();
        ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t))VFUNC(goalFinder, 4))(goalFinder, x, y, 1);
    } else {
        const uint32_t valueIndex = static_cast<uint32_t>(level) + 5u * static_cast<uint32_t>(transition);
        const int32_t value = *reinterpret_cast<const int32_t *>(kSpreadValueTableAddress + 4u * valueIndex);
        game::roles::buildings::CBuildingSiteRole::SetCellKindAndTile(x, y, value);
        game::simulation::CDecoObjects::Instance().RemoveCellObject(x, y, 0u);
        engine::IGfxEngine::Current()->UpdateWorldPosition(x, y);
    }

    int32_t result = level;
    for (uint32_t neighbour = 0; neighbour < kNeighbourCount; ++neighbour) {
        const int32_t offsetX = *reinterpret_cast<const int32_t *>(kNeighbourOffsetsAddress + 8u * neighbour);
        const int32_t offsetY = *reinterpret_cast<const int32_t *>(kNeighbourOffsetsAddress + 8u * neighbour + 4u);
        result = SpreadTransition(x + offsetX, y + offsetY, level - 1, transition);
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
