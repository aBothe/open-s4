/* config/TStaticConfigIntArray.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_TSTATICCONFIGINTARRAY_HPP
#define S4R_TSTATICCONFIGINTARRAY_HPP

#include "msvc6.h"

/* The template TStaticConfigIntArray<N> of S4_Main.exe (RTTI ".?AV?$TStaticConfigIntArray@$07@@", "@$05@" and "@$03@"; vtables
 * 0x5D7A6C, 0x5D68E0 and 0x5E8B2C). The three instances have the same code at different addresses. Its destructor body stores
 * the vtable 0x5C5A40 (CConfigVar's) and nothing else. The int array it is named after starts at +8 (GUESS from the getter). */
namespace config {
class TStaticConfigIntArray {
public:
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

#endif
