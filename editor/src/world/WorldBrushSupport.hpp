/* WorldBrushSupport.hpp - globals and small helpers shared by the landscape tools of src\world (the brush 0x4182F0, the
 * landscape smoothing 0x41E2E0, the height smoothing 0x41F200 / 0x420070 and the hills 0x41FD30). The helpers hold code
 * that the originals repeat inline; they are not functions of the original. Names of globals are guesses from their use. */
#ifndef S4E_WORLD_WORLDBRUSHSUPPORT_HPP
#define S4E_WORLD_WORLDBRUSHSUPPORT_HPP

#include <stdint.h>

#include "Original.hpp"
#include "msvc6.h"
#include "tools/NeighbourCells.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor {
namespace world {

/* 0x4858DC: set when a tool could not finish its change; the stroke is then taken back */
inline int32_t &ToolFailed() { return OriginalGlobal<int32_t>(0x4858DC); }

/* 0x46C8E0: the brush scatters its cells (guess) */
inline int32_t BrushJitterOption() { return OriginalGlobal<int32_t>(0x46C8E0); }
/* 0x46C8D4: the selected party (guess) */
inline int32_t SelectedParty() { return OriginalGlobal<int32_t>(0x46C8D4); }
/* 0x46C900: the brush size of the hill tool (guess) */
inline int32_t HillBrushSize() { return OriginalGlobal<int32_t>(0x46C900); }

inline int32_t MapWidth() { return tools::MapWidthGlobal(); }

inline bool InMap(int32_t coordinate) { return coordinate >= 0 && coordinate < tools::MapWidthGlobal(); }
inline bool InMap(int32_t x, int32_t y) { return InMap(x) && InMap(y); }

/* IGfxEngine::UpdateWorldPosition of one cell */
inline void UpdateCell(int32_t cell) { UpdateWorldPosition()(Engine(), cell); }

/* the cell and its six neighbours; the first and last rows are left out as a whole */
inline void UpdateCellAndNeighbours(int32_t cell) {
    UpdateCell(cell);
    int32_t width = MapWidth();
    if (cell >= width + 1) {
        UpdateCell(cell - 1);
        UpdateCell(cell - MapWidth() - 1);
        UpdateCell(cell - MapWidth());
        width = MapWidth();
    }
    if (cell < (width - 1) * width - 1) {
        UpdateCell(cell + 1);
        UpdateCell(cell + MapWidth() + 1);
        UpdateCell(cell + MapWidth());
    }
}

/* IGfxEngine::SetDarkLand (import slot 0x445078, stdcall with the engine first) */
using SetDarkLandFunction = void(CC_STDCALL *)(void *engine, int32_t x, int32_t y, uint32_t dark);
inline SetDarkLandFunction SetDarkLand() { return OriginalGlobal<SetDarkLandFunction>(0x445078); }

/* takes the dark land off a cell whose new type cannot carry it: the types 0..8, 0x20..0x23, 0x50, 0x51, 0x80, 0x81 */
inline void RemoveDarkLand(int32_t cell, uint32_t type) {
    if ((Ground()[cell].flags & 0x40) == 0)
        return;
    if (!(type <= 8 || (type >= 0x20 && type <= 0x23) || type == 0x50 || type == 0x51 || type == 0x80 || type == 0x81))
        return;
    UndoLog()->Append(cell, 0xD, 0);
    void *engine = Engine();
    if (engine != nullptr)
        SetDarkLand()(engine, cell % MapWidth(), cell / MapWidth(), 0);
}

/* clears the byte per cell of the smoothing marks */
inline void ClearSmoothingMarks() {
    int32_t width = MapWidth();
    __builtin_memset(SmoothingMarks(), 0, static_cast<uint32_t>(width * width));
}

} // namespace world
} // namespace editor

#endif
