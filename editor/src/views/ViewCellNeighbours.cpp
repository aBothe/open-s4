/* ViewCellNeighbours.cpp - 0x424300 (CountMatchingNeighbours), cdecl. Every branch of the listing was followed; the
 * six neighbour blocks below are in the order of the listing. The sign handling of the listing (cdq, xor, sub) leaves
 * the values 0 and 1 unchanged, so it is not repeated here. */
#include "views/ViewCellNeighbours.hpp"

#include "Original.hpp"

namespace editor {
namespace views {

namespace {

constexpr uintptr_t kWidthAddress = 0x4571A0;     /* the grid width (cells per row) */
constexpr uintptr_t kCellArrayAddress = 0x48DB18; /* pointer to the 4 byte cells */
constexpr uintptr_t kCellKindOffset = 1;          /* the kind is the byte at +1 of each cell */
constexpr int32_t kCellStride = 4;

/* 1 for kind 0 and for the kinds 0x60 to 0x63, else 0 (the listing counts the same kinds for every neighbour) */
int32_t MatchesKind(int32_t kind)
{
    if (kind == 0)
        return 1;
    return (kind >= 0x60 && kind <= 0x63) ? 1 : 0;
}

int32_t KindOfCell(const uint8_t *cells, int32_t index)
{
    return static_cast<int32_t>(cells[kCellStride * index + kCellKindOffset]);
}

} // namespace

/* 0x424300 (cdecl; ret) */
int32_t CountMatchingNeighbours(int32_t x, int32_t y, int32_t index)
{
    const int32_t width = OriginalGlobal<int32_t>(kWidthAddress);
    const uint8_t *cells = OriginalGlobal<const uint8_t *>(kCellArrayAddress);

    const bool xInside = x >= 0 && x < width;
    const bool xLeftInside = x - 1 >= 0 && x - 1 < width;
    const bool xRightInside = x + 1 >= 0 && x + 1 < width;
    const bool yInside = y >= 0 && y < width;
    const bool yAboveInside = y - 1 >= 0 && y - 1 < width;
    const bool yBelowInside = y + 1 >= 0 && y + 1 < width;

    int32_t count = 0;
    /* above left: index - width - 1 */
    if (yAboveInside && xLeftInside)
        count += MatchesKind(KindOfCell(cells, index - width - 1));
    /* above: index - width */
    if (yAboveInside && xInside)
        count += MatchesKind(KindOfCell(cells, index - width));
    /* right: index + 1 */
    if (yInside && xRightInside)
        count += MatchesKind(KindOfCell(cells, index + 1));
    /* below right: index + width + 1 */
    if (yBelowInside && xRightInside)
        count += MatchesKind(KindOfCell(cells, index + width + 1));
    /* below: index + width */
    if (yBelowInside && xInside)
        count += MatchesKind(KindOfCell(cells, index + width));
    /* left: index - 1 */
    if (yInside && xLeftInside)
        count += MatchesKind(KindOfCell(cells, index - 1));
    return count;
}

/* hook entry of CountMatchingNeighbours */
int32_t S4R_CountMatchingNeighbours(int32_t x, int32_t y, int32_t index) { return CountMatchingNeighbours(x, y, index); }

} // namespace views
} // namespace editor
