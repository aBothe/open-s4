/* game/CMapCheck.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMAPCHECK_HPP
#define S4R_CMAPCHECK_HPP

#include "msvc6.h"

/* CMapCheck (RTTI vtable 0x5E894C). Rebuilt here: the key hash (0x4F0510, cdecl, five arguments) and
 * its slot 0 (0x4F04E0, stdcall, ret 0x14), which passes its five arguments to the hash in the same order.
 * The table compare (slot 1, 0x4F0570) and the table filler (0x4F0470) stay original. */
class CMapCheck {
public:
    /* one 16-byte record of the table at 0x65D520 (the filler 0x4F0470 stays original); the record with value 0 ends the table */
    struct Record {
        const char *text;
        uint32_t key1;
        uint32_t key2;
        uint32_t value;
    };

    /* 0x4F0510 */
    static uint32_t CC_CDECL KeyHash(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
    /* 0x4F04E0 (slot 0) */
    static uint32_t CC_STDCALL KeyHashSlot0(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
    /* 0x4F05D0 (cdecl): false for an empty name, true for an empty needle; otherwise a lowercase copy of name (at most 1023
     * bytes) is searched with strstr for needle (needle is used as it is) */
    static bool CC_CDECL Match(const char *name, const char *needle);
    /* 0x4F0570 (slot 1, stdcall, ret 0xc): the value of the first record whose key1 and key2 equal the arguments and whose text
     * matches name by Match; 0 when none does */
    static uint32_t CC_STDCALL Lookup(const char *name, uint32_t key1, uint32_t key2);
};

#endif
