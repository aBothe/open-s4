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

    static const uint32_t kVtable = 0x005DC0E8;   /* CErrorMessages' vtable, stored at +0x00 */
    static const uint32_t kInstance = 0x007B8B3C; /* the global object the store at 0x4E3B20 writes (its owner is not named) */

    /* 0x4E3B20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
};

/* hook entry (CErrorMessages.cpp): the original calling convention */
uint32_t CC_FASTCALL S4R_CErrorMessages_ReadCode(const uint32_t *code); /* 0x4E3AE0 */

/* hook thunk of CErrorMessages::SetVtableOnly (0x4E3B20) */
void CC_CDECL S4R_CErrorMessages_SetVtableOnly();

#endif
