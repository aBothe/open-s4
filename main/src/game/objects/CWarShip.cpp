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

uint32_t game::simulation::CWarShip::GlobalWord62C50C()
{
    return *reinterpret_cast<const uint32_t *>(0x0062C50Cu);
}

uint32_t CC_THISCALL S4R_CWarShip_GlobalWord62C50C(game::simulation::CWarShip *self)
{
    return self->GlobalWord62C50C();
}

/* 0x46D290 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
uint32_t game::simulation::CWarShip::Slot5()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    ((void(CC_THISCALL *)(void *))0x00467600u)(this);
    if ((*reinterpret_cast<const uint32_t *>(self + 0x14) & 0x200u) != 0) {
        const uint8_t ratio = ((uint8_t(CC_THISCALL *)(void *))0x00467D30u)(this);
        *reinterpret_cast<uint8_t *>(0x00732CACu) = ratio;
        const uint8_t level = ((uint8_t(CC_THISCALL *)(void *))0x0046D1F0u)(this);
        *reinterpret_cast<uint8_t *>(0x00732CADu) = level;
    }
    return 0x00732C98u;
}

uint32_t CC_THISCALL S4R_CWarShip_Slot5(game::simulation::CWarShip *self)
{
    const uint32_t result = self->Slot5();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46D1B0 (thiscall, one stack argument; ret 4): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot27(const uint8_t *object)
{
    if (object == nullptr || *reinterpret_cast<const uint32_t *>(object + 4) != 0x11u
        || *reinterpret_cast<const uint32_t *>(object + 8) != 0xDu) {
        ((void(CC_THISCALL *)(void *, const uint8_t *))0x0046A8F0u)(this, object);
        return;
    }
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + 0x10);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint8_t found = ((uint8_t(CC_THISCALL *)(void *, uint32_t, int32_t))0x0046D570u)(this, x, y);
    if (found == 0) {
        ((void(CC_THISCALL *)(void *, const uint8_t *))0x0046A8F0u)(this, object);
    }
}

void CC_THISCALL S4R_CWarShip_Slot27(game::simulation::CWarShip *self, const uint8_t *object)
{
    self->Slot27(object);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}
