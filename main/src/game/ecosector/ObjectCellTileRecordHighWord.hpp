/* game/ecosector/ObjectCellTileRecordHighWord.hpp - 0x49DE20 (ObjectCellTileRecordHighWord.cpp): cdecl, one stack argument (the
 * object), ret 4, returns the high word of the record of the object's cell or 0. The name is a guess. */
#pragma once

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::ecosector {

/* 0x49DE20 (cdecl, one stack argument: the object; ret 4; returns eax = the high word of the tile record of the cell, or 0) */
uint32_t CC_CDECL S4R_ObjectCellTileRecordHighWord_49DE20(game::simulation::ObjectBase *object);

}
