/* CRandomMaps.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CRandomMaps (RTTI CRandomMaps, vtable 0x5E8EF8). Rebuilt here: the getters at vtable slots 3 (0x4F1DA0), 14 (0x4F2F30)
 * and 15 (0x4F2F40). The fields are named after their use in those functions; their meaning is not known yet (the
 * names are guesses). The rest of the class is not yet rebuilt.
 */
#ifndef S4R_CRANDOMMAPS_HPP
#define S4R_CRANDOMMAPS_HPP

#include <stddef.h>
#include "msvc6.h"

class CRandomMaps {
public:
    /* Vtable slot 3 at 0x4F1DA0 (thiscall, no stack argument; ret): returns the dword at +0x10. The whole function is
     * `mov eax, [ecx+0x10]; ret`. */
    uint32_t ReturnDword10();

    /* Vtable slot 14 at 0x4F2F30 (thiscall, no arguments; ret 0): returns the dword at +0x0C when the byte at +0x04 is not 0,
     * otherwise 0. */
    uint32_t ReturnDword0CIfFlag04();

    /* Vtable slot 15 at 0x4F2F40 (thiscall, no arguments; ret 0): returns the dword at +0x08 plus 0xC4 (an offset into the
     * object that +0x08 points to) when the byte at +0x04 is not 0 and the dword at +0x08 is not 0; otherwise 0. */
    uint32_t ReturnDword08Plus0xC4IfFlag04();

    void    *vtable;     /* +0x00: the vtable (0x5E8EF8) */
    uint8_t  flag04;     /* +0x04: a flag (name a guess from the getters at slots 14 and 15) */
    uint32_t dword08;    /* +0x08: a value or a pointer (0 = none), read by slot 15 */
    uint32_t dword0C;    /* +0x0C: a value, read by slot 14 */
    uint32_t dword10;    /* +0x10: a value, read by slot 3 */
};

static_assert(offsetof(CRandomMaps, vtable) == 0x00, "vtable");
static_assert(offsetof(CRandomMaps, flag04) == 0x04, "flag04");
static_assert(offsetof(CRandomMaps, dword08) == 0x08, "dword08");
static_assert(offsetof(CRandomMaps, dword0C) == 0x0C, "dword0C");
static_assert(offsetof(CRandomMaps, dword10) == 0x10, "dword10");

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self); /* 0x4F1DA0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword0CIfFlag04(CRandomMaps *self); /* 0x4F2F30 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04(CRandomMaps *self); /* 0x4F2F40 */

#endif
