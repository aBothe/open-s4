/* ViewRegionGrid.hpp - a square grid of the editor's map views: width at +0, count at +4, a word per cell at +8 (0x0F0F =
 * not labelled yet), and a byte kind per cell from +0x0C on (the byte array is 1 MB inside the object, cleared by 0x424FA0).
 * The owner allocates the object; the layout is the one of info::CellWordGrid (whose release is ported in info). The name
 * is a guess from the labelling of connected cells (0x425020, 0x425080). */
#ifndef S4E_VIEWS_VIEWREGIONGRID_HPP
#define S4E_VIEWS_VIEWREGIONGRID_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

class ViewRegionGrid {
public:
    /* 0x424FA0 (thiscall, one stack argument: the width; ret 4; returns this in eax). Clears the kinds, allocates the words
     * (2 * width * width bytes, 0x444568) and sets every word to 0x0F0F. */
    ViewRegionGrid *Initialize(int32_t width);

    /* 0x425020 (thiscall, one stack argument: the kind; ret 4). Every cell of that kind that is not labelled yet gets the next
     * count (Count) as its label, one label per connected run of cells (LabelRun). */
    void LabelRegions(int32_t kind);

    /* 0x425080 (thiscall, four stack arguments: x, y, label, kind; ret 0x10). Labels the run of unlabelled cells of the kind
     * around (x, y) and recurses into the rows above and below. */
    void LabelRun(int32_t x, int32_t y, int32_t label, int32_t kind);

    /* the byte array of the kinds starts at +0x0C of the object */
    uint8_t *CellKindBytes();
    uint8_t CellKind(int32_t index);
    bool IsUnlabelledOfKind(int32_t index, int32_t kind);

    int32_t Width;
    int32_t Count;
    uint16_t *CellWords;
};

static_assert(__builtin_offsetof(ViewRegionGrid, Width) == 0x00, "ViewRegionGrid::Width");
static_assert(__builtin_offsetof(ViewRegionGrid, Count) == 0x04, "ViewRegionGrid::Count");
static_assert(__builtin_offsetof(ViewRegionGrid, CellWords) == 0x08, "ViewRegionGrid::CellWords");

/* 0x424FA0 hook entry of ViewRegionGrid::Initialize */
ViewRegionGrid *CC_THISCALL S4R_ViewRegionGrid_Initialize(ViewRegionGrid *self, int32_t width);
/* 0x425020 hook entry of ViewRegionGrid::LabelRegions */
void CC_THISCALL S4R_ViewRegionGrid_LabelRegions(ViewRegionGrid *self, int32_t kind);
/* 0x425080 hook entry of ViewRegionGrid::LabelRun */
void CC_THISCALL S4R_ViewRegionGrid_LabelRun(ViewRegionGrid *self, int32_t x, int32_t y, int32_t label, int32_t kind);

} // namespace views
} // namespace editor

#endif
