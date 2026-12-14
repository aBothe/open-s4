/* game/OwnedMembersRelease.hpp - 0x507EE0 (thiscall, no arguments; ret 0): releases the two owned members of an object. */
#ifndef S4R_OWNEDMEMBERSRELEASE_HPP
#define S4R_OWNEDMEMBERSRELEASE_HPP

#include "msvc6.h"

namespace game {
/* 0x507EE0: the owner class is not named (see ObjectBase_Members.cpp, where the same release is the field10 release):
   releases the object at +0x08 (its virtual slot 6, [eax+0x18], with self as argument, then the member is zeroed) and the object at
   +0x14 (its virtual slot 0 with 1 as argument, the scalar deleting destructor, then zeroed). */
void ReleaseOwnedMembers(void *self);
}

void CC_THISCALL S4R_ReleaseOwnedMembers(void *self);

#endif
