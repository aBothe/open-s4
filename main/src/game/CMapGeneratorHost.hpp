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

    /* 0x4F1700 (thiscall, no arguments; ret 0; virtual slot 4): returns the int32 at +0x138 (the field is not named yet) */
    int32_t ReturnField138();

    /* 0x4F1710 (thiscall, no arguments; ret 0; virtual slot 5): returns the int32 at +0x13C (the field is not named yet) */
    int32_t ReturnField13C();

    /* 0x4F16F0 (thiscall, no arguments; ret 0; virtual slot 3): returns the int32 at +0xD0 (the field is not named yet) */
    int32_t ReturnField0D0();

    /* 0x4F1720 (thiscall, no arguments; ret 0; virtual slot 8): returns false (the name is a guess from the value) */
    bool ReturnFalse();

    /* 0x4F1C30 (thiscall, three arguments: the index, the value A, the value B; ret 0xC; virtual slot 7): when the index is
       1 to 8, stores the value A at +0xD8 + index * 4 and the value B at +0xFC + index * 4 (two tables of 8 dwords, the names
       are not known); other indexes do nothing. */
    void SetTablePair(int32_t index, int32_t valueA, int32_t valueB);
};

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CMapGeneratorHost_Slot0(CMapGeneratorHost *self, int32_t unused);
bool CC_THISCALL S4R_CMapGeneratorHost_ReturnFalse(CMapGeneratorHost *self);
int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField138(CMapGeneratorHost *self);
int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField13C(CMapGeneratorHost *self);
int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField0D0(CMapGeneratorHost *self);
void CC_THISCALL S4R_CMapGeneratorHost_SetTablePair(CMapGeneratorHost *self, int32_t index, int32_t valueA, int32_t valueB);

#endif
