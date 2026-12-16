/* util/CStringEngine.hpp - the CStringEngine class (RTTI CStringEngine, vtable 0x5F4DAC; the base of CStringEngineEx, vtable 0x5F4DA0,
   which is a separate class in CStringEngineEx.hpp here). Its only code is the scalar deleting destructor 0x4F4FF0 and the pure
   virtual 0x5B037A (the CRT handler, not rebuilt). */
#ifndef S4R_CSTRINGENGINE_HPP
#define S4R_CSTRINGENGINE_HPP

#include "msvc6.h"

class CStringEngine {
public:
    /* the vtable pointer (0x5F4DAC for CStringEngine itself) */
    uintptr_t vtable;

    /* 0x4F4FF0 (thiscall, one argument: the flags; ret 4; slot 0 of the vtable): the scalar deleting destructor. Stores the CStringEngine
       vtable and frees the object (0x5AFEF6) when bit 0 of the flags is set. Returns this. */
    CStringEngine *DeletingDestructor(uint32_t flags);
};

/* the hook entry (thiscall) */
CStringEngine *CC_THISCALL S4R_CStringEngine_DeletingDestructor(CStringEngine *self, uint32_t flags);

#endif
