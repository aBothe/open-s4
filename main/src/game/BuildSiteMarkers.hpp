/* game/BuildSiteMarkers.hpp - the building spot markers around the view while a building is being placed. Not a class
 * of the original (the name is ours): it replaces the scan of 0x4AFB20, which marks a window in four ticks and then the
 * whole map. The markers live in the icon map (util::TSparseMapU8::IconLayer); this keeps which cells have been marked. */
#ifndef S4R_GAME_BUILDSITEMARKERS_HPP
#define S4R_GAME_BUILDSITEMARKERS_HPP

#include <stdint.h>

namespace game {

class BuildSiteMarkers {
public:
    static BuildSiteMarkers &Instance() { return s_instance; }

    /* cells for the terrain between two of the screen points of ScreenCells */
    static constexpr int32_t kScreenMargin = 2;

    /* The map cells on screen plus `margin` cells (columns left to right (end), rows top to bottom (last)), clamped to the
       map. The original takes only the points at the top left and bottom right of the screen, which leaves out what the
       terrain height brings into view elsewhere, above all at the top right (BUGS.md) */
    static void ScreenCells(int32_t margin, int32_t &left, int32_t &top, int32_t &right, int32_t &bottom);

    /* a building is picked: forget the marked cells and mark those around the view */
    void Start(uint32_t player, uint32_t pos);
    /* when the view comes close to the border of the marked cells (scrolling, zoom, a jump on the minimap), mark the ones
       around the new view that are not marked yet */
    void Follow(uint32_t player, uint32_t pos);

private:
    static BuildSiteMarkers s_instance;

    /* markers for the cells of columns x0..x1 (end) and rows y0..y1 (last) that have none yet */
    static void Mark(uint32_t player, uint32_t pos, int32_t x0, int32_t y0, int32_t x1, int32_t y1);

    /* the marked cells, as ScreenCells */
    int32_t left_;
    int32_t top_;
    int32_t right_;
    int32_t bottom_;
};

} // namespace game

#endif
