/**
 * @file CBBObject.cpp
 * @brief util (CBBObject)
 * @details
 *   CBBObject (`util/CBBObject.hpp`): the scalar deleting destructor 0x4A3010 (its only virtual function). Read in full.
 */

/* util/CBBObject.cpp - CBBObject: the scalar deleting destructor (0x4A3010, slot 0) */
#include "s4.h"
#include "StoreVtable.hpp"
#include "util/CBBObject.hpp"

namespace util {

/* 0x4A3010: stores the vtable; with bit 0 of the flags set the object is deleted (operator delete, 0x5AFEF6);
   returns the object */
CBBObject *CBBObject::ScalarDeleting(uint32_t flags)
{
    vtable = VTBL_CBBObject;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x4A3000: stores VTBL_CBBObject only (no delete, no return value) */
void CBBObject::SetVtableOnly()
{
    StoreVtable(this, VTBL_CBBObject);
}

} /* namespace util */

/* 0x4A3010 (slot 0) */
util::CBBObject *CC_THISCALL S4R_CBBObject_ScalarDeleting(util::CBBObject *self, uint32_t flags)
{
    return self->ScalarDeleting(flags);
}

void CC_THISCALL S4R_CBBObject_SetVtableOnly(util::CBBObject *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
