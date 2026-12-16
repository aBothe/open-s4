/* game/MapCellRelease.cpp - 0x526040 (see the header). The cell release 0x525ED0 is an original function (cdecl, two arguments:
   the object and its dword +0x18), called at its address. */
#include "s4.h"
#include "game/map/MapCellRelease.hpp"
#include "game/movement/CWalking.hpp"

namespace game::map {

/* 0x526040 (cdecl, one argument; ret 0) */
void ReleaseMapCell(void *object)
{
    uint8_t *o = static_cast<uint8_t *>(object);
    if (*reinterpret_cast<uint16_t *>(o + 0x1C) == 0xFFFF)
        return;
    const uint32_t cell = *reinterpret_cast<uint32_t *>(o + 0x18);
    S4R_CWalking_Unregister(reinterpret_cast<game::movement::CWalking *>(object), static_cast<int>(cell));
}

}

void CC_CDECL S4R_ReleaseMapCell(void *object)
{
    game::map::ReleaseMapCell(object);
}
