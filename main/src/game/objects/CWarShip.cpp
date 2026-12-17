/**
 * @file CWarShip.cpp
 * @brief CWarShip (RTTI, primary vtable 0x5CB250, derived from CVehicle)
 * @details
 *   Partial: virtual slot 55 (0x46CF30). The rest of the class is not rebuilt yet.
 */

#include "msvc6.h"
#include "s4.h"
#include "game/objects/CWarShip.hpp"

uint32_t game::simulation::CWarShip::ClassConstant()
{
    return 4;
}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self)
{
    return self->ClassConstant();
}
