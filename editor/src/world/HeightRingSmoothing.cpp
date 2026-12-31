/* HeightRingSmoothing.cpp - 0x420070 (see HeightRingSmoothing.hpp). Transcribed from the listing; the names of the locals
 * follow the decompiled hint. The rings are walked by views::S4R_NextRingOffset, as in the original. */
#include "world/HeightRingSmoothing.hpp"

#include "views/HexSpiral.hpp"
#include "world/HeightSmoothing.hpp"
#include "world/MapTerrain.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace world {

namespace {

int32_t SmallerOf(int32_t first, int32_t second) { return second < first ? second : first; }

void MarkCell(int32_t cell, uint8_t bits) {
    SmoothingMarks()[cell] = static_cast<uint8_t>(SmoothingMarks()[cell] | bits);
}

} // namespace

int32_t CC_CDECL HeightRingSmoothing::Smooth(int32_t centreX, int32_t centreY) {
    bool blocked = false;        /* a cell that must not be touched ends the walk */
    bool anyCellChanged = false;
    bool markedCellSeen = false; /* a cell of the walk carries a mark (mask 0x0E) */
    int32_t ring = 1;
    int32_t ringCells = 6;       /* six cells for the first ring, six more for each further ring */

    for (;;) {
        int32_t offsetX = 0;
        int32_t offsetY = 0;
        views::S4R_NextRingOffset(&offsetX, &offsetY, ring);
        bool ringChanged = false;

        for (int32_t step = 0; step < ringCells; ++step) {
            views::S4R_NextRingOffset(&offsetX, &offsetY, 0);
            int32_t cellX = centreX + offsetX;
            int32_t cellY = centreY + offsetY;
            if (!InMap(cellX, cellY))
                continue;
            int32_t cell = cellY * MapWidth() + cellX;

            if ((SmoothingMarks()[cell] & 0x0E) != 0)
                markedCellSeen = true;
            if ((SmoothingMarks()[cell] & 0x03) != 0)
                continue;

            /* a cell of type 8 or less (water) is made flat; any other type is raised to at least 1 */
            GroundCell &ground = Ground()[cell];
            if (ground.type <= 8) {
                if (ground.height != 0) {
                    ground.height = 0;
                    UpdateCell(cell);
                    MarkCell(cell, 0x02);
                    continue;
                }
            } else if (ground.height == 0) {
                ground.height = 1;
                UpdateCell(cell);
                MarkCell(cell, 0x02);
            }

            uint8_t highestAbove = 0;
            uint8_t lowestAbove = 0;
            uint8_t highestBelow = 0;
            uint8_t lowestBelow = 0;
            HeightSmoothing::NeighbourRangesOfMarked(cell, cellX, cellY, &highestAbove, &lowestAbove, &highestBelow,
                                                     &lowestBelow);
            int32_t height = Ground()[cell].height;
            int32_t dropByAbove = (height - highestAbove) + 7;
            int32_t dropByBelow = (height - highestBelow) + 5;
            int32_t raiseByAbove = (lowestAbove - height) + 5;
            int32_t raiseByBelow = (lowestBelow - height) + 7;
            int32_t dropStep = SmallerOf(dropByAbove, dropByBelow);
            int32_t raiseStep = SmallerOf(raiseByAbove, raiseByBelow);

            MapTerrain::NeighbourHeightRanges(cell, cellX, cellY, &highestAbove, &lowestAbove, &highestBelow,
                                              &lowestBelow);
            int32_t dropLimit = SmallerOf((height - highestAbove) + 7, (height - highestBelow) + 5);
            int32_t raiseLimit = SmallerOf((lowestAbove - height) + 5, (lowestBelow - height) + 7);

            if (raiseLimit < 0 || dropLimit < 0) {
                /* a cell with a blocking flag or a flag of the landscape stops the walk; the original does not
                 * change this cell in that case */
                if ((CellInformation()[cell].flags & 0x08) != 0 || (CellFlags()[cell] & 0x03) != 0) {
                    blocked = true;
                    break;
                }
                if (raiseLimit < dropLimit) {
                    if (raiseLimit < 0)
                        height += raiseStep;
                } else if (dropLimit < 0) {
                    height -= dropStep;
                }
                if (height > 0xE1)
                    height = 0xE1;
                else if (height < 0)
                    height = 0;
                Ground()[cell].height = static_cast<uint8_t>(height);
                UpdateCell(cell);
                ringChanged = true;
                anyCellChanged = true;
                MarkCell(cell, 0x01);
            }
        }

        if (!ringChanged || blocked) {
            ++ring;
            ringCells += 6;
            if ((!anyCellChanged && !markedCellSeen) || blocked || HillBrushSize() + 5 <= ring)
                return 1;
            anyCellChanged = false;
            markedCellSeen = false;
        }
    }
}

} // namespace world
} // namespace editor
