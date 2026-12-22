/*
 * Grid.cpp - the landscape grid setter of GfxEngine.dll, rebuilt (original at 0x18C2E89A, cdecl, ret).
 *
 * It stores the grid parameters that the landscape draw function (0x18C23568) reads from its globals:
 *   0x18C3A72C  gridMode     the first argument, unchanged
 *   0x18C3A734  gridWidth    (float) columnsPlusOne - 1
 *   0x18C3A738  gridHeight   (float) rowsPlusOne - 1
 *   0x18C3A730  gridFlags    the fourth argument, unchanged
 * The caller passes the clip size plus one (0x18C38FD8 / 0x18C38FDC + 1), so the stored values are the clip size.
 * The original decrements its stack copies of the arguments in place; the caller does not read them again, so the
 * rebuild does not write them.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/landscape/Grid.hpp"

namespace engine::gfxengine::landscape {

/* 0x18C2E89A (rebuilt): cdecl, four stack arguments; no return value */
void Grid::Set(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags)
{
    Mode() = mode;
    Width() = (float)(columnsPlusOne - 1);
    Height() = (float)(rowsPlusOne - 1);
    Flags() = flags;
}

} // namespace engine::gfxengine::landscape
