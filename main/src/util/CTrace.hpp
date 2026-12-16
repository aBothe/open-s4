/* util/CTrace.hpp - the CTrace class (RTTI name CTrace, vtable 0x5F4FE0; one virtual function, the scalar deleting destructor
   0x4F68E0). Its object is 0x10 bytes or more: +4 a serial from the global at 0x7D27E4, +8 a value, +0xC the link of a global list
   (head 0x7D27EC). The constructor 0x4F6910 (one argument, ret 4) that fills them is not rebuilt yet: its globals are not named. */
#ifndef S4R_CTRACE_HPP
#define S4R_CTRACE_HPP

#include "msvc6.h"

class CTrace {
public:
    /* 0x4F6950 (thiscall, no arguments; ret): the base destructor. It only stores the CTrace vtable (0x5F4FE0) into the object, so a
       derived object is left with the CTrace vtable. The deleting destructor 0x4F68E0 calls it first. */
    void BaseDestructor();

    /* 0x4F6900 (thiscall, one argument that is not read; ret 4): stores the CTrace vtable into the object and returns the object
       (eax). The argument is unused by the original; its meaning is not known. */
    CTrace *Init(uint32_t unused);
};

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CTrace_BaseDestructor(CTrace *self);
CTrace *CC_THISCALL S4R_CTrace_Init(CTrace *self, uint32_t unused);

#endif
