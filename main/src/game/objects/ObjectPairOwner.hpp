/* game/objects/ObjectPairOwner.hpp - the object pair check of 0x43CB10 (ObjectPairOwner.cpp). Free function: the owner of the
 * class is not known yet, so the this pointer is passed as void *. */
#pragma once

#include "msvc6.h"

namespace game::objects {

/* 0x43CB10 (thiscall, self is ecx, the first object id is the one stack argument): see ObjectPairOwner.cpp */
bool ObjectPairOwnerCheck(void *self, uint32_t firstId);

} /* namespace game::objects */

bool CC_THISCALL S4R_ObjectPairOwnerCheck43CB10(void *self, uint32_t firstId); /* 0x43CB10 (ret 4) */
