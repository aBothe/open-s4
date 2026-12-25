/*
 * DrawShadow.hpp - the hook entries of the software object draws. Each entry runs the port; with S4REBUILD_DRAWDIFF=N
 * set, every Nth call runs the original first, puts the memory back, runs the port and compares all writes (the
 * engine's data sections and the destination surface between its clip limits).
 * S4REBUILD_DRAWDIFF_SLOT=0..6 compares only that slot; S4REBUILD_SKIP=ObjectDraw0..6 leaves a port out.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_DRAWSHADOW_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_DRAWSHADOW_HPP

#include "engine/gfxengine/objectdraw/ObjectDrawProc.hpp"

namespace engine::gfxengine::objectdraw {

class DrawShadow {
public:
    static constexpr int kProcCount = 7;
    /* the function to install at the original entry of proc slot Slot (0..6); a template so that the hook table
     * stays a constant, which tools\checkgfxrets.py reads from the built DLL */
    template <int Slot> static uint8_t CC_CDECL Run(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
