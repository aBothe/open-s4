/*
 * HeightLiftTable.cpp - 0x18C06D30 and 0x18C06D70 of GfxEngine.dll.
 */
#include "s4.h"
#include "engine/gfxengine/HeightLiftTable.hpp"
#include "engine/gfxengine/CameraViewState.hpp"

namespace engine::gfxengine {

void HeightLiftTable::Fill(int32_t *table, const float &scale)
{
    for (int32_t i = 0; i < kEntries; ++i) {
        int64_t lift;
        /* fild; fmul dword; fistp qword, as the original: fistp rounds as the current control word says */
        __asm__ volatile("fildl  %[i]\n\t"
                         "fmuls  %[scale]\n\t"
                         "fistpll %[lift]\n\t"
                         : [lift] "=m"(lift)
                         : [i] "m"(i), [scale] "m"(scale)
                         : "st");
        table[i] = static_cast<int32_t>(lift);
    }
}

void HeightLiftTable::FillMain() { Fill(Main(), CameraViewState::TriangleScale()); }

void HeightLiftTable::FillCamera() { Fill(Camera(), CameraViewState::CameraTriangleScale()); }

} /* namespace engine::gfxengine */
