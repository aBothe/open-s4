/* game/objects/IAnimatedEntity.hpp - the animated entity's interface part (RTTI IAnimatedEntity, vtable 0x5C2530; the base part of
   CBuilding and CPile, see EntityConstants.hpp). Only the scalar deleting destructor (slot 2) is rebuilt here.
   Namespace game::simulation. */
#ifndef S4R_IANIMATEDENTITY_HPP
#define S4R_IANIMATEDENTITY_HPP

#include "msvc6.h"

namespace game::simulation {

class IAnimatedEntity {
public:
    /* 0x40D8F0 (thiscall, one stack argument: the flags; ret 4; virtual slot 2 of IAnimatedEntity 0x5C2530): the scalar deleting
       destructor. The destructor body 0x40D8B0 (thiscall, no arguments, ret 0; not rebuilt) runs on this; with bit 0 of the flags
       the object is freed through 0x5AFEF6. Returns this. */
    IAnimatedEntity *ScalarDeleting(uint32_t flags);

    /* 0x40D8B0 (thiscall, no arguments; ret 0): the destructor body of the interface. The vptr becomes 0x5C2530; each 0x18-byte
       element of the array from +0x38 up to +0x3C gets the vptr 0x5C2524 (the element class is not named); the array is freed with
       operator delete (0x5AFEF6); the words +0x38, +0x3C and +0x40 become 0; the object base's destructor (0x472570, ObjectBase::Destruct,
       not rebuilt) runs last. No fs:[0] frame in the listing. */
    void DestructBody();
};

}

/* the hook entry for 0x40D8F0 (thiscall: the entity in ecx; the flags are the stack argument; ret 4) */
game::simulation::IAnimatedEntity *CC_THISCALL S4R_IAnimatedEntity_ScalarDeleting(game::simulation::IAnimatedEntity *self, uint32_t flags);
/* the hook entry for 0x40D8B0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_IAnimatedEntity_DestructBody(game::simulation::IAnimatedEntity *self);

#endif
