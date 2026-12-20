/*
 * GfxLandscapeGrid.cpp - the landscape grid setter of GfxEngine.dll, rebuilt (original at 0x18C2E89A, cdecl, ret).
 *
 * It stores the grid parameters that the landscape draw function (0x18C23568) reads from its globals:
 *   0x18C3A72C  gridMode     the first argument, unchanged
 *   0x18C3A734  gridWidth    (float) columnsPlusOne - 1
 *   0x18C3A738  gridHeight   (float) rowsPlusOne - 1
 *   0x18C3A730  gridFlags    the fourth argument, unchanged
 * The caller passes the clip size plus one (0x18C38FD8 / 0x18C38FDC + 1), so the stored values are the clip size.
 * The original decrements its stack copies of the arguments in place; the caller does not read them again, so the
 * rebuild does not write them.
 *
 * Owner: none of the classes of the rebuild (a setter of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

/* 0x18C2E89A (rebuilt): cdecl, four stack arguments; no return value */
void S4R_GfxSetLandscapeGrid(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags)
{
    GridMode() = mode;
    GridWidth() = (float)(columnsPlusOne - 1);
    GridHeight() = (float)(rowsPlusOne - 1);
    GridFlags() = flags;
}

} // namespace engine::gfxengine
