/* MapGrids_Fixup.cpp - 0x41D1F0: the passes over the whole map that the bits of MapFixup select, in this order. The
 * meanings in the comments are guesses; the byte operations are the original's. */
#include "world/MapGrids.hpp"

#include <string.h>

#include "Original.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/LandscapeSmoothing.hpp"
#include "world/MapFixup.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

namespace {

/* 0x485130: a byte of bits per landscape type, filled at run time */
const uint8_t *GroundTypeBits() { return reinterpret_cast<const uint8_t *>(OriginalAddress(uintptr_t(0x485130))); }

/* 0x41E2E0 (LandscapeSmoothing::Spread, cdecl, x, y and a null pointer): evens the heights from a start cell (guess), using
 * the smoothing marks */
void SmoothFrom(int32_t x, int32_t y) {
    LandscapeSmoothing::Spread(x, y, nullptr);
}

void NewGround(int32_t width) {
    int32_t cellCount = static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(width));
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        Ground()[cell].type = 7;
        Ground()[cell].height = 0;
        Ground()[cell].state = 0;
        Ground()[cell].flags = 8;
        CellInformation()[cell].object = 0;
        CellInformation()[cell].unknown3 = 0;
        CellInformation()[cell].owner = 0;
        CellInformation()[cell].flags = 1;
        SmoothingMarks()[cell] = 0;
        CellFlags()[cell] = 0;
    }
    for (int32_t cell = 0; cell < cellCount; ++cell)
        UpdateWorldPosition()(Engine(), cell);
    memset(MinimapGrid(), 0, static_cast<uint32_t>(cellCount) * 2);
    memset(CellWords(), 0, static_cast<uint32_t>(cellCount) * 2);
}

/* a cell of the seven wide edge: grass (type 7) with the smoothing mark 8 */
void SetEdgeCell(int32_t cell) {
    Ground()[cell].type = 7;
    SmoothingMarks()[cell] = 8;
}

void ClearSmoothingMarks() {
    int32_t width = tools::MapWidthGlobal();
    memset(SmoothingMarks(), 0, static_cast<uint32_t>(width) * static_cast<uint32_t>(width));
}

/* kFixupFlattenEdges: for every index along the edges, the seven cells inward from each of the four sides */
void FlattenEdges(int32_t width) {
    constexpr int32_t kEdgeDepth = 7;
    int32_t lastRow = (width - 1) * width;
    for (int32_t cell = 0; cell < width; ++cell) {
        CellFlags()[cell * width] &= 0xFE;
        CellFlags()[cell * width + width - 1] &= 0xFE;
        CellFlags()[cell] &= 0xFE;
        CellFlags()[lastRow + cell] &= 0xFE;
    }
    for (int32_t index = 0; index < width; ++index) {
        int32_t row = index * width;
        for (int32_t depth = 0; depth < kEdgeDepth; ++depth)
            SetEdgeCell(row + depth);
        SmoothFrom(0, index);
        ClearSmoothingMarks();
        for (int32_t depth = 0; depth < kEdgeDepth; ++depth)
            SetEdgeCell(row + width - 1 - depth);
        SmoothFrom(width - 1, index);
        ClearSmoothingMarks();
        for (int32_t depth = 0; depth < kEdgeDepth; ++depth)
            SetEdgeCell(depth * width + index);
        SmoothFrom(index, 0);
        ClearSmoothingMarks();
        for (int32_t depth = 0; depth < kEdgeDepth; ++depth)
            SetEdgeCell(lastRow - depth * width + index);
        SmoothFrom(index, width - 1);
        ClearSmoothingMarks();
    }
}

void BlockEdgeCells(int32_t width) {
    int32_t lastRow = (width - 1) * width;
    for (int32_t cell = 0; cell < width; ++cell) {
        CellFlags()[cell * width] |= 1;
        CellFlags()[cell * width + width - 1] |= 1;
        CellFlags()[cell] |= 1;
        CellFlags()[lastRow + cell] |= 1;
    }
}

/* kFixupShoreAndBorderGround: over the inner cells; a cell of type 0x30 next to water (type 0) becomes type 8 */
void ShoreAndBorderGround(int32_t width) {
    if (BuildingList() != nullptr)
        BuildingList()->MarkBorderCells();
    if (width - 1 <= 1)
        return;
    for (int32_t row = 1; row < width - 1; ++row) {
        for (int32_t column = 1; column < width - 1; ++column) {
            int32_t cell = row * width + column;
            UpdateWorldPosition()(Engine(), cell);
            GroundCell *ground = Ground();
            if (ground[cell].type == 0x50 || ground[cell].type == 0x51)
                CellInformation()[cell].flags &= 0xFE;
            ground = Ground();
            if (ground[cell].type != 0x30)
                continue;
            bool nextToWater = ground[cell - width - 1].type == 0 || ground[cell - width].type == 0 ||
                               ground[cell - 1].type == 0 || ground[cell + 1].type == 0 ||
                               ground[cell + width].type == 0;
            if (ground[cell + width + 1].type == 0 || nextToWater) {
                ground[cell].type = 8;
                CellInformation()[cell].flags |= 1;
                Ground()[cell].height = 0;
                UpdateWorldPosition()(Engine(), cell);
            } else {
                CellInformation()[cell].flags &= 0xFE;
                if (Ground()[cell].height == 0) {
                    Ground()[cell].height = 1;
                    UpdateWorldPosition()(Engine(), cell);
                }
            }
        }
    }
}

/* the value the object catalog gives a map object: the sum of the first two bytes of its three byte entry */
int32_t CatalogBlockValue(uint32_t object) {
    const int8_t *entry = reinterpret_cast<const int8_t *>(ObjectCatalogBytes()) + 3 * object;
    int32_t first = entry[0];
    int32_t second = entry[1];
    return first + second;
}

} // namespace

void CC_CDECL MapGrids::Fixup(int32_t width, uint32_t fixups) {
    if (fixups & kFixupResetMapObjects)
        MapObjectList()->ResetAll();
    if (fixups & kFixupNewGround)
        NewGround(width);
    int32_t cellCount = static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(width));

    if (fixups & kFixupBlockByGroundTable) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            if (GroundTypeBits()[Ground()[cell].type] & 0x10)
                CellInformation()[cell].flags |= 1;
        }
    }
    if (fixups & kFixupClearShading) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            Ground()[cell].state &= 0xC7;
            Ground()[cell].state &= 0xF8;
            UpdateWorldPosition()(Engine(), cell);
        }
    }
    if (fixups & kFixupCopyShadingFlags) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            GroundCell &ground = Ground()[cell];
            ground.flags = (ground.state & 0x10) ? (ground.flags | 0x40) : (ground.flags & 0xBF);
            ground.flags = (ground.state & 0x20) ? (ground.flags | 0x80) : (ground.flags & 0x7F);
            UpdateWorldPosition()(Engine(), cell);
        }
    }
    if (fixups & kFixupClearBlockedFlags) {
        for (int32_t cell = 0; cell < cellCount; ++cell)
            CellInformation()[cell].flags = 0;
        /* only the first four bytes of the cell flags, as the original */
        memset(CellFlags(), 0, 4);
    }
    if (fixups & kFixupFlattenEdges)
        FlattenEdges(width);
    if (fixups & kFixupBlockEdgeCells)
        BlockEdgeCells(width);
    if (fixups & kFixupShoreAndBorderGround)
        ShoreAndBorderGround(width);
    if (fixups & kFixupConvertOldGroundTypes) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            uint8_t type = Ground()[cell].type;
            if (type == 8) {
                Ground()[cell].type = 0x30;
                CellInformation()[cell].flags &= 0xFE;
            } else if (type > 0x4F && type <= 0x51) {
                CellInformation()[cell].flags |= 1;
            }
            Ground()[cell].state &= 0x7F;
        }
    }
    if (fixups & kFixupMarkTerritory) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            if (!(CellFlags()[cell] & 2))
                continue;
            uint32_t object = CellInformation()[cell].object;
            if (object != 0 && CatalogBlockValue(object) == 0)
                continue;
            if (Ground()[cell].type <= 8)
                CellInformation()[cell].flags |= 2;
            else
                CellInformation()[cell].flags |= 0x40;
        }
    }
    if (fixups & kFixupClearStateBits) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            Ground()[cell].state &= 0xC7;
            Ground()[cell].state &= 0xF8;
            CellInformation()[cell].flags &= 0xBF;
            if (Ground()[cell].type <= 8)
                CellInformation()[cell].flags &= 0xFD;
        }
    }
    if (fixups & kFixupClearStateByte) {
        for (int32_t cell = 0; cell < cellCount; ++cell)
            Ground()[cell].state = 0;
    }
}

} // namespace world
} // namespace editor
