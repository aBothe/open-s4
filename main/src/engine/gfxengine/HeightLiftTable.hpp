/*
 * HeightLiftTable.hpp - the tables of the screen y offset ("lift") of a terrain height, one for the main view and one
 * for the camera window: entry i is i times the view's triangle scale. The pointer 0x18C76738 selects the table the
 * draw code reads.
 */
#ifndef S4R_ENGINE_GFXENGINE_HEIGHTLIFTTABLE_HPP
#define S4R_ENGINE_GFXENGINE_HEIGHTLIFTTABLE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class HeightLiftTable {
public:
    static const int32_t kEntries = 512;

    static int32_t *Main() { return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(GFX_ADDR(S4R_mainLift))); }
    static int32_t *Camera() { return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(GFX_ADDR(S4R_cameraLift))); }

    /* 0x18C06D30 (cdecl, no arguments): fills the main table from the main triangle scale (0x18C39060) */
    static void FillMain();
    /* 0x18C06D70 (cdecl, no arguments): fills the camera table from the camera triangle scale (0x18C39064) */
    static void FillCamera();

private:
    static void Fill(int32_t *table, const float &scale);
};

static_assert(HeightLiftTable::kEntries * sizeof(int32_t) == 0x18C7545C - 0x18C74C5C, "main lift table size");
static_assert(HeightLiftTable::kEntries * sizeof(int32_t) == 0x18C74A3C - 0x18C7423C, "camera lift table size");

} /* namespace engine::gfxengine */

#endif
