/**
 * @file FindPathLandingCell.cpp
 * @brief game::astar::FindPathLandingCell (0x467AA0, cdecl; see FindPathLandingCell.hpp). The name is a guess.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/astar/FindPathLandingCell.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"

namespace game::astar {

namespace {
/* the shape steps: signed bytes, dx then dy, four bytes per entry, at 0x5F8130 (19 entries) */
const uint32_t kShapeStepTable = EXE_ADDRESS(0x005F8130u);
/* the ring steps: signed bytes, dx then dy, four bytes per entry, at 0x5F81C4 (54 entries) */
const uint32_t kRingStepTable = EXE_ADDRESS(0x005F81C4u);
constexpr int kShapeCount = 0x13;
constexpr int kRingCount = 54;
/* the path search's mode word and result size (the caller's frame of the original) */
constexpr unsigned kPathMode = 0x300u;
constexpr unsigned kPathResultSize = 0x58u;

/* one signed step component (0 = dx, 1 = dy) of a step table entry; the entry is a byte address in the table */
int32_t StepComponent(uint32_t entry, uint32_t component)
{
    return static_cast<int8_t>(GAME_VAR(uint8_t, entry + component));
}
} // namespace

int FindPathLandingCell(unsigned start, unsigned goal, int32_t *out)
{
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;

    uint8_t result[kPathResultSize];
    const int found = AStarTiling::FindPath(game::map::MapPosition(static_cast<int>(start)),
                                            game::map::MapPosition(static_cast<int>(goal)), result, kPathMode);
    if (found <= 0) {
        return 0;
    }

    /* the first dword of the result: the packed position (x in the low word, y in the high word, signed) */
    const uint32_t anchor = *reinterpret_cast<const uint32_t *>(result);
    const int32_t x = static_cast<int32_t>(anchor & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(anchor) >> 16;
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t cellBase = static_cast<uint32_t>(width * y) + static_cast<uint32_t>(x);
    const uint16_t *shape = game::map::Landscape::Get().ShipWords();

    int shapeIndex = 0;
    for (; shapeIndex < kShapeCount; ++shapeIndex) {
        const uint32_t cell = static_cast<uint32_t>(game::movement::WalkTables::RingOffsets()[shapeIndex]) + cellBase;
        if ((shape[cell] & 0xC300u) == 0xC000u) {
            break;
        }
    }
    if (shapeIndex == kShapeCount) {
        return 0;
    }

    const uint32_t stepAddr = kShapeStepTable + 4u * static_cast<uint32_t>(shapeIndex);
    const int32_t dx = x + StepComponent(stepAddr, 0u);
    const int32_t dy = y + StepComponent(stepAddr, 1u);
    if (dx < 0) {
        return 0;
    }

    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    for (int i = 0; i < kRingCount; ++i) {
        const uint32_t entry = kRingStepTable + 4u * static_cast<uint32_t>(i);
        const int32_t ex = dx + StepComponent(entry, 0u);
        const int32_t ey = dy + StepComponent(entry, 1u);
        /* both coordinates must be on the map (unsigned compares, as the original's sbb pairs) */
        if (static_cast<uint32_t>(ey) < static_cast<uint32_t>(width) && static_cast<uint32_t>(ex) < static_cast<uint32_t>(width)) {
            const uint32_t flagIndex = static_cast<uint32_t>(width) * static_cast<uint32_t>(ey) + static_cast<uint32_t>(ex);
            if ((flags[flagIndex] & 1u) == 0u) {
                out[0] = dx;
                out[1] = dy;
                out[2] = ex;
                out[3] = ey;
                return 1;
            }
        }
    }
    return 0;
}

} // namespace game::astar

/* the hook entry (cdecl) */
int CC_CDECL S4R_FindPathLandingCell(unsigned start, unsigned goal, int32_t *out)
{
    return game::astar::FindPathLandingCell(start, goal, out);
}
