/* game/MapCellRelease.hpp - 0x526040 (cdecl, one argument: the object; ret 0): when the low word of the object's field1C is not 0xFFFF,
   CWalking::Unregister (0x525ED0) runs with the object and its pos. */
#pragma once

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::map {

/* 0x526040 */
void ReleaseMapCell(simulation::ObjectBase *object);

}

void CC_CDECL S4R_ReleaseMapCell(game::simulation::ObjectBase *object);
