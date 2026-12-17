/* CRandomMaps.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CRandomMaps (RTTI CRandomMaps, vtable 0x5E8EF8). Only the getter at vtable slot 3 (0x4F1DA0) is rebuilt here: it returns the
 * dword at +0x10. The rest of the class is not yet rebuilt.
 */
#ifndef S4R_CRANDOMMAPS_HPP
#define S4R_CRANDOMMAPS_HPP

#include "msvc6.h"

class CRandomMaps {
public:
    /* Vtable slot 3 at 0x4F1DA0 (thiscall, no stack argument; ret): returns the dword at +0x10. The whole function is
     * `mov eax, [ecx+0x10]; ret`. */
    uint32_t ReturnDword10();
};

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self); /* 0x4F1DA0 */

#endif
