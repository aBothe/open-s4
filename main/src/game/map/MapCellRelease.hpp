/* game/MapCellRelease.hpp - 0x526040 (cdecl, one argument: the object; ret 0): when the object's word +0x1C is not 0xFFFF, the
   cell release 0x525ED0 runs with the object and its dword +0x18. The cell release is not rebuilt yet: it is called at its
   original address. */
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
