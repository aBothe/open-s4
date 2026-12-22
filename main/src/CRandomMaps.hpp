/* CRandomMaps.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CRandomMaps (RTTI CRandomMaps, vtable 0x5E8EF8). Rebuilt here: the vtable slots 1 (0x4F1DC0, cleanup), 2 (0x4F1EE0,
 * run the generator), 3 (0x4F1DA0), 4 (0x4F2220), 8 (0x4F26B0), 14 (0x4F2F30), 15 (0x4F2F40) and 16 (0x4F1D80, scalar
 * deleting destructor). Slots 6 (0x4F2370) and 7 (0x4F2240) are not rebuilt. The fields are named after their use; their
 * meaning is not fully known yet (the names are guesses).
 */
#ifndef S4R_CRANDOMMAPS_HPP
#define S4R_CRANDOMMAPS_HPP

#include <stddef.h>
#include "msvc6.h"

class CRandomMaps {
public:
    /* Vtable slot 16 at 0x4F1D80 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. Runs
     * ReleaseOwned(), then deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    CRandomMaps *ScalarDeletingDtor(uint32_t flags);

    /* Vtable slot 1 at 0x4F1DC0 (thiscall, no arguments; ret 0): clears flag04, deletes the host at +0x08 through its
     * vtable slot 9 (the scalar deleting destructor with flag 1), frees the buffer at +0x0C and releases the object at
     * +0x10 through its vtable slot 0 (with flag 1). Each pointer is cleared after its release. */
    void ReleaseOwned();

    /* Vtable slot 2 at 0x4F1EE0 (thiscall, no arguments; ret 0): when flag04 is set, runs MapGenerator.dll
     * GenerateRandomMap on the host at +0x08 (stdcall), then calls CMapGeneratorHost method 0x4F1C60 on the host with
     * the dword at +0x10; returns true. Otherwise returns false. */
    bool RunGenerator();

    /* Vtable slot 4 at 0x4F2220 (thiscall, two arguments: a, then a string-like object s; ret 8): calls vtable slot 5
     * (0x14) of this with (a, the char pointer at s+4), or with the empty string (the C library's, import slot 0x5C1478)
     * when that pointer is 0. Returns the result of that call. */
    uint32_t ForwardToSlot5(void *a, const void *s);

    /* Vtable slot 8 at 0x4F26B0 (thiscall, two arguments: s, then b; ret 8): the pointer passed on is 0 when the length at
     * s+8 is 0; otherwise the char pointer at s+4, or the empty string when that pointer is 0. Calls vtable slot 9 (0x24)
     * of this with (that pointer, b) and returns its result. */
    uint32_t Slot8(const void *s, uint32_t b);

    /* Vtable slot 14 at 0x4F2F30 (thiscall, no arguments; ret 0): returns the dword at +0x0C when the byte at +0x04 is not 0,
     * otherwise 0. */
    uint32_t ReturnDword0CIfFlag04();

    /* Vtable slot 15 at 0x4F2F40 (thiscall, no arguments; ret 0): returns the dword at +0x08 plus 0xC4 (an offset into the
     * object that +0x08 points to) when the byte at +0x04 is not 0 and the dword at +0x08 is not 0; otherwise 0. */
    uint32_t ReturnDword08Plus0xC4IfFlag04();

    /* Vtable slot 3 at 0x4F1DA0 (thiscall, no stack argument; ret): returns the dword at +0x10. The whole function is
     * `mov eax, [ecx+0x10]; ret`. */
    uint32_t ReturnDword10();

    void    *vtable;     /* +0x00: the vtable (0x5E8EF8) */
    uint8_t  flag04;     /* +0x04: a flag (name a guess from the getters at slots 14 and 15) */
    uint32_t dword08;    /* +0x08: a CMapGeneratorHost pointer (0 = none), read by slots 1, 2, 15 and 16 */
    uint32_t dword0C;    /* +0x0C: a buffer (0xC800 bytes, made by the constructor at 0x4F1E00; freed by slot 1), read by slot 14 */
    uint32_t dword10;    /* +0x10: an object with a vtable (0x47C bytes, made by 0x4F1E00; its slot 0 is the destructor), read by slots 1, 2 and 3 */
};

static_assert(offsetof(CRandomMaps, vtable) == 0x00, "vtable");
static_assert(offsetof(CRandomMaps, flag04) == 0x04, "flag04");
static_assert(offsetof(CRandomMaps, dword08) == 0x08, "dword08");
static_assert(offsetof(CRandomMaps, dword0C) == 0x0C, "dword0C");
static_assert(offsetof(CRandomMaps, dword10) == 0x10, "dword10");

/* the hook entries (thiscall) */
CRandomMaps *CC_THISCALL S4R_CRandomMaps_ScalarDeletingDtor(CRandomMaps *self, uint32_t flags); /* 0x4F1D80 */
void CC_THISCALL S4R_CRandomMaps_ReleaseOwned(CRandomMaps *self); /* 0x4F1DC0 */
bool CC_THISCALL S4R_CRandomMaps_RunGenerator(CRandomMaps *self); /* 0x4F1EE0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ForwardToSlot5(CRandomMaps *self, void *a, const void *s); /* 0x4F2220 */
uint32_t CC_THISCALL S4R_CRandomMaps_Slot8(CRandomMaps *self, const void *s, uint32_t b); /* 0x4F26B0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self); /* 0x4F1DA0 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword0CIfFlag04(CRandomMaps *self); /* 0x4F2F30 */
uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04(CRandomMaps *self); /* 0x4F2F40 */

#endif
