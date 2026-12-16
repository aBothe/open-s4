/* game/MapCellRelease.cpp - 0x526040 (see the header). The cell release 0x525ED0 is an original function (cdecl, two arguments:
   the object and its dword +0x18), called at its address. */
#include "s4.h"
#include "game/map/MapCellRelease.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::map {

/* 0x526040 (cdecl, one argument; ret 0) */
void ReleaseMapCell(simulation::ObjectBase *object)
{
    if (static_cast<uint16_t>(object->field1C) == 0xFFFF)
        return;
    S4R_CWalking_Unregister(reinterpret_cast<game::movement::CWalking *>(object), static_cast<int>(object->pos));
}

}

void CC_CDECL S4R_ReleaseMapCell(game::simulation::ObjectBase *object)
{
    game::map::ReleaseMapCell(object);
}
