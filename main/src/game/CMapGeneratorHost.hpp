/* game/CMapGeneratorHost.hpp - the CMapGeneratorHost class (RTTI CMapGeneratorHost, vtable 0x5E8DF8). Only the vtable is declared
   here: the class's fields are not mapped yet (slot 3 reads a field at +0xD0). The class name comes from the RTTI name. */
#ifndef S4R_CMAPGENERATORHOST_HPP
#define S4R_CMAPGENERATORHOST_HPP

#include "msvc6.h"

class CMapGeneratorHost {
public:
    /* +0: the vtable pointer (0x5E8DF8 for CMapGeneratorHost itself) */
    uintptr_t vtable;

    /* 0x4F16E0 (thiscall, one argument, ret 4; virtual slot 0): returns the constant 2. The argument is not read. The name is a
       guess from the slot. */
    int32_t Slot0(int32_t unused);
};

/* the hook entry (thiscall) */
int32_t CC_THISCALL S4R_CMapGeneratorHost_Slot0(CMapGeneratorHost *self, int32_t unused);

#endif
