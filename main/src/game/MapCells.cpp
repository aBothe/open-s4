/*
 * MapCells.cpp - queries of the map cells (the object table, the cell word table at 0x6829A4)
 */
#include "s4.h"
#include "game/MapCells.hpp"

namespace game::simulation {

/* 0x40fc80 */
bool CC_STDCALL S4R_CellObjectInRange(int cell)
{
    uint16_t index = GAME_VAR(uint16_t *, 0x006829A4)[cell];
    if (index == 0)
        return false;
    uint8_t *obj = (uint8_t *)((void **)0x00738A4C)[index];
    if (obj[0x0A] != 0x20)
        return false;
    uint16_t w = *(uint16_t *)(obj + 0x0C);
    return w >= 0xC1 && w <= 0xD0;
}

}