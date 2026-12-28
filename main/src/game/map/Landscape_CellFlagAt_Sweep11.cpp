/* game/map/Landscape_CellFlagAt_Sweep11.cpp - Landscape::CellFlagAt (0x5236E0, stdcall, two arguments x and y, ret 8). */
#include "msvc6.h"
#include "game/map/Landscape.hpp"

namespace game::map {

/* 0x5236E0 (stdcall, two stack arguments x and y; ret 8; returns the cell byte zero-extended). The index is y * Size() + x. */
uint32_t Landscape::CellFlagAt(uint32_t x, uint32_t y)
{
    const Landscape landscape = Get();
    return landscape.CellFlags()[static_cast<uint32_t>(landscape.Size()) * y + x];
}

}

/* 0x5236E0 (stdcall, two stack arguments; ret 8) */
uint32_t CC_STDCALL S4R_Landscape_CellFlagAt(uint32_t x, uint32_t y)
{
    uint32_t result = game::map::Landscape::CellFlagAt(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
