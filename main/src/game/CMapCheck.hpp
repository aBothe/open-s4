/* game/CMapCheck.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMAPCHECK_HPP
#define S4R_CMAPCHECK_HPP

#include "msvc6.h"

/* CMapCheck (RTTI vtable 0x5E894C). Rebuilt here: the key hash (0x4F0510, cdecl, five arguments) and
 * its slot 0 (0x4F04E0, stdcall, ret 0x14), which passes its five arguments to the hash in the same order.
 * The table compare (slot 1, 0x4F0570) and the table filler (0x4F0470) stay original. */
class CMapCheck {
public:
    /* 0x4F0510 */
    static uint32_t CC_CDECL KeyHash(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
    /* 0x4F04E0 (slot 0) */
    static uint32_t CC_STDCALL KeyHashSlot0(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
};

#endif
