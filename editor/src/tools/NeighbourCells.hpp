/* NeighbourCells.hpp - helpers for the walks over a cell and the cells around it that the editor's object and entry
 * functions share. */
#ifndef EDITOR_TOOLS_NEIGHBOURCELLS_HPP
#define EDITOR_TOOLS_NEIGHBOURCELLS_HPP

#include <stdint.h>

#include "Original.hpp"
#include "tools/ToolGlobals.hpp"
#include "views/HexSpiral.hpp"

namespace editor {
namespace tools {

/* 0x4286C0: a nonzero restart sets both offsets to 0, otherwise it steps to the next cell */
inline void NextCellOffset(int32_t *offsetX, int32_t *offsetY, int32_t restart) {
    views::S4R_NextSpiralOffset(offsetX, offsetY, restart);
}

/* 0x44826C from index 1: the number of cells within a radius (index = radius + 1). The catalog of the original is not
 * expected to give an index above 13 (string data follows the table); it is kept at 13 here (deviation). */
inline int32_t CellCountOfSize(int32_t size) {
    static const int32_t kCellCounts[14] = {0, 1, 7, 19, 37, 61, 91, 127, 169, 217, 271, 331, 397, 469};
    if (size <= 0) {
        return 0;
    }
    return kCellCounts[size > 13 ? 13 : size];
}

inline bool IsOnMap(int32_t x, int32_t y) {
    int32_t width = MapWidthGlobal();
    return x >= 0 && x < width && y >= 0 && y < width;
}

/* 0x485130: one byte of flags per ground type, filled at run time (bit 0x10: the cells of that type are blocked; guess) */
inline uint8_t GroundTypeFlagByte(uint8_t groundType) { return (&OriginalGlobal<uint8_t>(0x485130))[groundType]; }

} // namespace tools
} // namespace editor

#endif
