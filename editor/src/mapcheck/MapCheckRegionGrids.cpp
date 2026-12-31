/* MapCheckRegionGrids.cpp - see MapCheckRegionGrids.hpp. Ported from 0x4204D2 to 0x420619 and from 0x423CF6 (the release
 * calls of the destructor 0x423E00, which is ReleaseCellWords 0x425000 and then free). */
#include "mapcheck/MapCheckRegionGrids.hpp"

#include <stdlib.h>

#include "info/CellWordGrid.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"

namespace editor {
namespace mapcheck {

namespace {

/* the size of a ViewRegionGrid object: 12 bytes of header, then one kind byte per cell of a 1024 x 1024 map */
constexpr size_t kRegionGridBytes = 0x10000C;

/* bit 0 of CellInfo byte 2 marks a cell for the first grid (the test at 0x42052A) */
constexpr uint8_t kMarkedCellFlag = 1;

/* the grid is allocated as the original does: operator new (0x444568) is malloc on the editor's heap */
views::ViewRegionGrid *AllocateRegionGrid() { return static_cast<views::ViewRegionGrid *>(malloc(kRegionGridBytes)); }

/* the kind byte of a cell of the grid (the byte array follows the 12 header bytes) */
uint8_t *KindBytes(views::ViewRegionGrid *grid) { return grid->CellKindBytes(); }

} // namespace

bool MapCheckRegionGrids::Build()
{
    const int32_t mapWidth = mapsupport::MapWidth();
    const uint8_t *cellInfo = objects::CellInfoGrid();

    /* first grid: 0x420513 to 0x42054B (a cell with CellInfo byte 2 bit 0 gets kind 1; the test uses the grid's width) */
    views::ViewRegionGrid *block = AllocateRegionGrid();
    if (block == nullptr)
        return false;
    First = block->Initialize(mapWidth);
    if (First == nullptr)
        return false;
    for (int32_t index = 0; index < mapWidth * mapWidth; ++index) {
        if ((cellInfo[index * 4 + 2] & kMarkedCellFlag) == 0 || index < 0)
            continue;
        if (index < First->Width * First->Width)
            KindBytes(First)[index] = 1;
    }
    /* 0x420555: LabelRegions(0) */
    First->LabelRegions(0);

    /* second grid: 0x420560 to 0x420598. It keeps CellInfo byte 1 (a kind, when nonzero) for each cell. */
    block = AllocateRegionGrid();
    if (block == nullptr)
        return false;
    Second = block->Initialize(mapWidth);
    if (Second == nullptr)
        return false;
    for (int32_t index = 0; index < mapWidth * mapWidth; ++index) {
        const uint8_t kind = cellInfo[index * 4 + 1];
        if (kind == 0 || index < 0)
            continue;
        if (index < Second->Width * Second->Width)
            KindBytes(Second)[index] = kind;
    }

    /* 0x4205ED to 0x420619: LabelRegions(s) for s = 1 .. SlotCount */
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    for (int32_t slot = 1; slot <= slotCount; ++slot)
        Second->LabelRegions(slot);
    return true;
}

void MapCheckRegionGrids::Release()
{
    if (Second != nullptr) {
        reinterpret_cast<info::CellWordGrid *>(Second)->ReleaseCellWords();
        free(Second);
    }
    if (First != nullptr) {
        reinterpret_cast<info::CellWordGrid *>(First)->ReleaseCellWords();
        free(First);
    }
}

} // namespace mapcheck
} // namespace editor
