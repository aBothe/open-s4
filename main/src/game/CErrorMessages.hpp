/* game/CErrorMessages.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CERRORMESSAGES_HPP
#define S4R_CERRORMESSAGES_HPP

#include "msvc6.h"

/* CErrorMessages (RTTI vtable 0x5DC0E8): its code slot 0x4E3AF0 maps an error code to its message text.
 * The table of entries at 0x654544 (two dwords each: the text, then an auxiliary pointer) is read-only data. */
class CErrorMessages {
public:
    struct Entry {
        const char *text; /* +0x00 */
        const void *aux;  /* +0x04 */
    };

    /* 0x4E3AF0 (stdcall, ret 4): the code is read through the pointer argument; code 1 selects entry 1
     * (the missing CD), any other code selects entry 0 ("Unknown Error"). */
    static const char *CC_STDCALL Text(const uint32_t *code);

    /* 0x4E3AE0 (fastcall, the pointer in ecx; ret 0): the dword the pointer points to (the code that Text reads first) */
    static uint32_t CC_FASTCALL ReadCode(const uint32_t *code);
};

/* hook entry (CErrorMessages.cpp): the original calling convention */
uint32_t CC_FASTCALL S4R_CErrorMessages_ReadCode(const uint32_t *code); /* 0x4E3AE0 */

#endif
