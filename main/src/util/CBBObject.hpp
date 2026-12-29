/* util/CBBObject.hpp - CBBObject (RTTI, vtable 0x5D6FE0): the base class of several game classes (CLogic, CFutureEvents and
 * the object CEffects owns). Its only virtual function is the destructor (slot 0: the scalar deleting destructor 0x4A3010).
 * Namespace util. */
#ifndef S4R_CBBOBJECT_HPP
#define S4R_CBBOBJECT_HPP

#include "msvc6.h"

namespace util {

class CBBObject {
public:
    /* The constructor's vptr store alone is the original's 0x4A3000 (thiscall, no stack argument; ret 0). */
    CBBObject() = default;
    /* slot 0. 0x4A3010 (thiscall, one argument: the flags, bit 0 = delete the object; ret 4) is the deleting form. */
    virtual ~CBBObject() = default;
};

static_assert(sizeof(CBBObject) == 4, "CBBObject is its vptr");

} /* namespace util */

/* hook entry point (CBBObject.cpp) */
/* returns self */
util::CBBObject *CC_THISCALL S4R_CBBObject_ScalarDeleting(util::CBBObject *self, uint32_t flags); /* 0x4A3010 */
void CC_THISCALL S4R_CBBObject_SetVtableOnly(util::CBBObject *self); /* 0x4A3000 */

#endif
