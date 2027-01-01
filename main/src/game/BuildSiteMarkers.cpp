/* game/BuildSiteMarkers.cpp - see the header */
#include "msvc6.h"
#include "game/BuildSiteMarkers.hpp"
#include "CInputProcessor.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "game/BuildSpotIcon.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "util/TSparseMapU8.hpp"

namespace game {

namespace {

/* the cells beyond the screen that get markers ahead of scrolling, and how close to their border the screen may come
   before they are moved */
constexpr int32_t kAhead = 16;
constexpr int32_t kAheadMin = 8;

} // namespace

BuildSiteMarkers BuildSiteMarkers::s_instance;

map::CellRectangle BuildSiteMarkers::ScreenCells(int32_t margin)
{
    constexpr int32_t kSteps = 8; /* points along the top and the bottom edge of the screen */

    engine::IGfxEngine *const gfx = engine::IGfxEngine::Current();
    /* the variant that also gives a cell for a point outside the map (the plain one gives cell 0, 0 there) */
    engine::gfxengine::RebuiltGfxEngine *const engine = engine::gfxengine::RebuiltGfxEngine::From(gfx);
    const int32_t width = gfx->GetOutputWidth();
    const int32_t height = gfx->GetOutputHeight();
    bool first = true;
    int32_t left = 0, top = 0, right = 0, bottom = 0;
    for (int32_t i = 0; i <= kSteps; ++i) {
        const int32_t screenX = 1 + (width - 3) * i / kSteps;
        for (int32_t edge = 0; edge < 2; ++edge) {
            int x = 0, y = 0;
            const int hit = engine->GetClosestMapPointOutsideMap(screenX, edge == 0 ? 1 : height - 2, x, y);
            /* Near the map's edge the engine's walk over the terrain can leave the map; it then gives cell 0, 0, and the
               box would reach across the whole map. The other points and the margin cover that part */
            if (hit < 0 && x == 0 && y == 0) {
                continue;
            }
            left = first || x < left ? x : left;
            top = first || y < top ? y : top;
            right = first || x > right ? x : right;
            bottom = first || y > bottom ? y : bottom;
            first = false;
        }
    }
    const int32_t limit = static_cast<int32_t>(map::Landscape::Get().Size()) - 5;
    const auto clamp = [limit](int32_t cell) { return cell < 4 ? 4 : (cell > limit ? limit : cell); };
    left = clamp(left - margin);
    top = clamp(top - margin);
    right = clamp(right + margin);
    bottom = clamp(bottom + margin);
    /* as in the original, the column of the rightmost point is left out and the row of the lowest one is not */
    return {left, top, right, bottom + 1};
}

/* The body of the original's passes (0x4AFB20): a cell of the player (bit in the flags at 0x832828) whose top node in
   the icon map is no marker gets the value of 0x427610, if that rates it. The original skips one more column after a
   block of another owner, which left gaps. */
void BuildSiteMarkers::Mark(uint32_t player, uint32_t pos, const map::CellRectangle &cells)
{
    const BuildSpotIcon base = CInputProcessor::RecordKindIsSeven(pos) ? BuildSpotIcon::Single : BuildSpotIcon::FirstRating;
    /* the player bit: (1 << player) >> 1 with the shift count masked to 5 bits; only its low byte is compared */
    const uint8_t mask = static_cast<uint8_t>(static_cast<int32_t>(1u << (player & 31u)) >> 1);
    util::TSparseMapU8 &icons = *util::TSparseMapU8::IconLayer();

    for (int32_t row = cells.top; row < cells.bottom; ++row) {
        const int32_t rowBase = (row >> 4) << 6;
        for (int32_t x = cells.left; x < cells.right; x++) {
            if ((map::CTiling::BlockOwnerByte(2u * static_cast<uint32_t>(rowBase + (x >> 4))) & mask) == 0) {
                x |= 15; /* to the end of the block of 16 cells */
                continue;
            }
            const uint8_t kind = icons.Lookup(x, static_cast<uint32_t>(row));
            if ((kind >= static_cast<uint8_t>(BuildSpotIcon::FirstRating) && kind <= static_cast<uint8_t>(BuildSpotIcon::LastRating))
                || kind == static_cast<uint8_t>(BuildSpotIcon::Single)) {
                continue;
            }
            /* 0x427610 (thiscall on 0x6E4F80; x, row, player, pos, 0; ret 0x14) */
            const buildings::LevellingRating rating = buildings::CBuildingLists::Instance().FindSite427610(
                x, row, static_cast<int>(player), static_cast<int>(pos), 0);
            if (rating > buildings::LevellingRating::None) {
                icons.Insert(x, static_cast<uint32_t>(row), BuildSpotValue(base, rating));
            }
        }
    }
}

void BuildSiteMarkers::Start(uint32_t player, uint32_t pos)
{
    marked_ = ScreenCells(kScreenMargin + kAhead);
    Mark(player, pos, marked_);
}

void BuildSiteMarkers::Follow(uint32_t player, uint32_t pos)
{
    if (marked_.Contains(ScreenCells(kScreenMargin + kAheadMin))) {
        return;
    }
    const map::CellRectangle wanted = ScreenCells(kScreenMargin + kAhead);
    wanted.ForEachPartOutside(marked_, [player, pos](const map::CellRectangle &part) { Mark(player, pos, part); });
    marked_ = wanted;
}

} // namespace game
