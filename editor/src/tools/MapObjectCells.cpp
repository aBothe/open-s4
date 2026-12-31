/* MapObjectCells.cpp - 0x4131A0 and 0x413260. */
#include "tools/MapObjectCells.hpp"

#include "Original.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

/* 0x48DB18: four bytes per cell; byte 1 is the ground type (guess) */
inline const uint8_t *GroundCells() { return OriginalGlobal<uint8_t *>(0x48DB18); }

/* 0x48DB08: the catalog of map objects; three signed bytes per object id from +0, and one byte per id from +0x36C */
inline const uint8_t *ObjectCatalog() { return OriginalGlobal<uint8_t *>(0x48DB08); }

/* 0x485130: one byte of flags per ground type, filled at run time */
inline uint8_t GroundTypeFlags(uint8_t groundType) { return (&OriginalGlobal<uint8_t>(0x485130))[groundType]; }

constexpr int32_t kObjectIdCount = 0x123;

/* 0x4286C0 (cdecl; a radius of 0 steps): not ported */
inline void NextNeighbourOffset(int32_t *offsetX, int32_t *offsetY, int32_t radius) {
    Original<void(CC_CDECL *)(int32_t *, int32_t *, int32_t)>(0x4286C0)(offsetX, offsetY, radius);
}

} // namespace

void MapObjectCells::ReaddObjects() {
    int32_t width = MapWidthGlobal();
    int32_t cellCount = width * width;
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        uint8_t flags = CellInfoGlobal()[cell * 4 + 2];
        if ((flags & 1) != 0 && (GroundTypeFlags(GroundCells()[cell * 4 + 1]) & 0x10) == 0 && (flags & 8) == 0) {
            CellInfoGlobal()[cell * 4 + 2] = static_cast<uint8_t>(flags & 0xFE);
        }
    }
    for (int32_t cell = 0; cell < cellCount; ++cell) {
        int32_t objectId = CellInfoGlobal()[cell * 4];
        if (objectId == 0) {
            continue;
        }
        CellInfoGlobal()[cell * 4] = 0;
        CellWordsGlobal()[cell] = 0;
        if (objectId < kObjectIdCount && ObjectCatalog()[objectId + 0x36C] != 0) {
            int32_t rowWidth = MapWidthGlobal();
            /* 0x413460 (thiscall, x, y, object id, flag; ret 0x10): adds the object; not ported */
            Original<void(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t)>(0x413460)(
                this, cell % rowWidth, cell / rowWidth, objectId, 0);
        }
    }
}

void CC_CDECL MapObjectCells::StampObjectCells() {
    int32_t width = MapWidthGlobal();
    int32_t cellCount = width * width;
    int32_t column = 0;
    int32_t row = 0;
    for (int32_t cell = 0; cell < cellCount; ++cell, ++column) {
        if (column >= width) {
            column = 0;
            ++row;
        }
        uint8_t objectId = CellInfoGlobal()[cell * 4];
        if (objectId == 0) {
            continue;
        }
        int32_t variation = (row + column) % 16;
        CellWordsGlobal()[cell] = static_cast<uint16_t>((variation << 8) + objectId);

        int32_t id = CellInfoGlobal()[cell * 4];
        const int8_t *catalog = reinterpret_cast<const int8_t *>(ObjectCatalog());
        int32_t first = id < kObjectIdCount ? catalog[id * 3] : 0;
        int32_t second = id < kObjectIdCount ? catalog[id * 3 + 1] : 0;
        int32_t size = first + second;
        if (size == 0) {
            size = 1;
        } else if (size >= 13) {
            size = 12;
        }
        /* 0x44826C from index 1: the cells a size covers. A negative sum (not expected) would read in front of the table in
         * the original; here it covers nothing */
        static const int32_t kCellsOfSize[13] = {0, 1, 7, 19, 37, 61, 91, 127, 169, 217, 271, 331, 397};
        int32_t steps = size > 0 ? kCellsOfSize[size] : 0;

        int32_t offsetX;
        int32_t offsetY;
        NextNeighbourOffset(&offsetX, &offsetY, 1);
        width = MapWidthGlobal();
        int32_t cellX = cell % width;
        int32_t cellY = cell / width;
        for (; steps > 0; --steps) {
            int32_t x = cellX + offsetX;
            int32_t y = offsetY + cellY;
            if (x >= 0 && x < width && y >= 0 && y < width) {
                CellFlagsGlobal()[y * width + cellX + offsetX] |= 2;
            }
            NextNeighbourOffset(&offsetX, &offsetY, 0);
            width = MapWidthGlobal();
        }
    }
}

void CC_THISCALL S4R_MapObjectCells_ReaddObjects(MapObjectCells *self) { self->ReaddObjects(); }

} // namespace tools
} // namespace editor
