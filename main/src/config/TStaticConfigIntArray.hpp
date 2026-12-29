/* config/TStaticConfigIntArray.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_TSTATICCONFIGINTARRAY_HPP
#define S4R_TSTATICCONFIGINTARRAY_HPP

#include "msvc6.h"

/* The template TStaticConfigIntArray<N> of S4_Main.exe (RTTI ".?AV?$TStaticConfigIntArray@$07@@", "@$05@" and "@$03@"; vtables
 * 0x5D7A6C, 0x5D68E0 and 0x5E8B2C). Their destructor bodies are the same code at different addresses (the constructors differ in the argument count). The destructor body stores
 * the vtable 0x5C5A40 (CConfigVar's) and nothing else. The int array it is named after starts at +8 (GUESS from the getter). */
namespace config {
class TStaticConfigIntArray {
public:
    const void *m_vptr;           /* +0x00: the vtable (0x5D7A6C for the $07 instance) */
    uint8_t     m_configBytes[4]; /* +4..+7: CConfigVar's m_valid, m_flag5, m_flag6 and m_flag7, set by the base constructor 0x599320 */
    int32_t     m_values[8];      /* +8: the eight ints of the constructor (value i at +8 + 4 * i); GUESS: the int array */

    /* 0x4B3040 ($07 instance; thiscall, ten stack arguments: section, key and the eight ints; ret 0x28; returns this): the base
       CConfigVar is constructed with the section, the key, 2 and 8 (0x599320, rebuilt: S4R_ConfigVarBase_ctor), then the vptr 0x5D7A6C
       is stored and the eight values go to +8..+0x24. */
    TStaticConfigIntArray *Initialise(const char *section, const char *key, const int32_t (&values)[8]);

    /* 0x4F0910 (the $03 instance, four ints; thiscall, six stack arguments: section, key, v0..v3; ret 0x18; returns this): the base
       CConfigVar is constructed with the section, the key, 2 and 4 (S4R_ConfigVarBase_ctor), then values[i] goes to +8 + 4 * i (i < 4)
       and the vptr 0x5E8B2C is stored. The $03 instance has its own vptr and its own argument count, so this is an overload. */
    TStaticConfigIntArray *Initialise(const char *section, const char *key, const int32_t (&values)[4]);

    /* 0x4B30C0 (the $07 instance), 0x48B430 ($05) and 0x4F0970 ($03): the destructor body; thiscall, no argument, plain ret:
       mov [ecx], 0x5C5A40 */
    void DestructBody();

    /* 0x4B30A0 ($07), 0x48B410 ($05) and 0x4F0950 ($03), slot 9; thiscall, ret 4; returns this: the scalar deleting destructor.
       Runs DestructBody, then deletes the object (operator delete 0x5AFEF6) when bit 0 of the flags is set */
    TStaticConfigIntArray *DeletingDestructor(uint8_t flags);

    /* 0x4B7950 and 0x4B7960 ($07, slots 4 and 3), 0x4F0C70 and 0x4F0C80 ($03, slots 4 and 3); thiscall, no argument, plain ret:
       lea eax, [ecx+8]; returns the address of the member at +8 (GUESS: the int array) */
    void *ReturnDataAddress();
};
}

/* hook thunks of the members above (file scope) */
config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_DeletingDestructor(config::TStaticConfigIntArray *self,
                                                                                    uint8_t flags); /* 0x4B30A0, 0x48B410, 0x4F0950 */
void *CC_THISCALL S4R_TStaticConfigIntArray_ReturnDataAddress(config::TStaticConfigIntArray *self); /* 0x4B7950, 0x4B7960, 0x4F0C70, 0x4F0C80 */
/* 0x4B3040 (thiscall, ten stack arguments: section, key, v0..v7; ret 0x28; returns self): thunk to TStaticConfigIntArray::Initialise */
config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_Construct(config::TStaticConfigIntArray *self, const char *section,
                                                                             const char *key, int32_t v0, int32_t v1, int32_t v2,
                                                                             int32_t v3, int32_t v4, int32_t v5, int32_t v6,
                                                                             int32_t v7);
/* 0x4F0910 (the $03 instance; thiscall, six stack arguments: section, key, v0..v3; ret 0x18; returns self): thunk to the
   four-int Initialise */
config::TStaticConfigIntArray *CC_THISCALL S4R_TStaticConfigIntArray_Construct4(config::TStaticConfigIntArray *self, const char *section,
                                                                              const char *key, int32_t v0, int32_t v1, int32_t v2,
                                                                              int32_t v3);

static_assert(sizeof(config::TStaticConfigIntArray) == 0x28, "TStaticConfigIntArray size");
static_assert(offsetof(config::TStaticConfigIntArray, m_values) == 8, "TStaticConfigIntArray::m_values");

#endif
