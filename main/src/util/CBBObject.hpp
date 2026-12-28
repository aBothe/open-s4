/* util/CBBObject.hpp - CBBObject (RTTI, vtable 0x5D6FE0): the base object of several game classes (the effects and the
 * objects that the original builds on the stack in its unwinding code). Its only virtual function is the deleting
 * destructor (slot 0, 0x4A3010); the other classes set this vtable in their own constructors (still original).
 * Namespace util. */
#ifndef S4R_CBBOBJECT_HPP
#define S4R_CBBOBJECT_HPP

#include "msvc6.h"

namespace util {

#define VTBL_CBBObject  ((const void *)EXE_ADDRESS(0x005D6FE0))

class CBBObject {
public:
    const void *vtable;  /* +0x00: VTBL_CBBObject */

    /* 0x4A3010 (thiscall, one argument: the flags, bit 0 = delete the object; ret 4): slot 0, the scalar deleting destructor.
       The argument is a dword on the stack; the original reads its low byte. */
    CBBObject *ScalarDeleting(uint32_t flags); /* returns this (eax) */

    /* 0x4A3000 (thiscall, no stack argument; ret 0): stores VTBL_CBBObject at this and nothing else (the base part of the
       constructors that set this vtable). */
    void SetVtableOnly();
};

static_assert(offsetof(CBBObject, vtable) == 0x00, "CBBObject::vtable");

} /* namespace util */

/* hook entry point (CBBObject.cpp) */
util::CBBObject *CC_THISCALL S4R_CBBObject_ScalarDeleting(util::CBBObject *self, uint32_t flags); /* 0x4A3010 */
void CC_THISCALL S4R_CBBObject_SetVtableOnly(util::CBBObject *self); /* 0x4A3000 */

#endif
