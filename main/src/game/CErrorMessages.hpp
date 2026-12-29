/* game/CErrorMessages.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CERRORMESSAGES_HPP
#define S4R_CERRORMESSAGES_HPP

#include "msvc6.h"

/* CErrorMessages (RTTI vtable 0x5DC0E8 in the original, one slot): its code slot 0x4E3AF0 maps an error code to its message
 * text. The object is kept in DLL storage (Instance()); the original's global at 0x7B8B3C is moved there.
 * The table of entries (0x654544 in the original; two dwords each: the text, then an auxiliary pointer) is in CErrorMessages.cpp. */
class CErrorMessages {
public:
    /* the dword at 0x7B8B44: counts the message names that the table does not know (the name is a guess from the use) */
    static uint32_t &Failures() { static uint32_t value{}; return value; } /* 0x7B8B44 */
    struct Entry {
        const char *text; /* +0x00 */
        const void *aux;  /* +0x04 */
    };

    /* 0x4E3AF0 (virtual, slot 0; thiscall, one stack argument, ret 4; returns the text pointer in eax): the code is read through
     * the pointer argument; code 1 selects entry 1 (the missing CD), any other code selects entry 0 ("Unknown Error"). */
    virtual const char *Text(const uint32_t *code);

    /* 0x4E3AE0 (fastcall, the pointer in ecx; ret 0): the dword the pointer points to (the code that Text reads first) */
    static uint32_t CC_FASTCALL ReadCode(const uint32_t *code);

    /* the one object, in DLL storage */
    static CErrorMessages *Instance();

    /* 0x4E3B20 (cdecl, no arguments; ret 0): constructs the object at Instance(); the start-up code runs it once */
    static void ConstructInstance();

    /* 0x4E3A20 (thiscall: ecx = the code (out); one stack argument (the name, const char *); ret 4; eax = the code pointer):
     * *code = 0, then a non-empty name equal to the aux string of entry 0 sets *code = 1. The original's loop tests entry 0 only
     * (its end test compares with the first entry's address). Otherwise the failure counter at 0x7B8B44 is raised and the
     * level-3 trace "Unkwown error message <%s>!" is written (the name, or "NULL"). */
    static uint32_t *FindCode(uint32_t *code, const char *name);

    /* 0x4E3AD0 (thiscall: ecx = the code cell (out); one stack argument (a pointer to the code to copy); ret 4; eax = the cell):
     * *destination = *source. CS4ErrorException keeps its code in the dword at +4; its constructor copies the code with this helper.
     * Defined in CErrorMessages_Sweep6.cpp. */
    static uint32_t *CopyCode(uint32_t *destination, const uint32_t *source);
};

static_assert(sizeof(CErrorMessages) == 4, "CErrorMessages is the vtable pointer only");

/* hook entry (CErrorMessages.cpp): the original calling convention */
const char *CC_THISCALL S4R_CErrorMessages_Text(CErrorMessages *self, const uint32_t *code); /* 0x4E3AF0 (slot 0, ret 4) */
uint32_t CC_FASTCALL S4R_CErrorMessages_ReadCode(const uint32_t *code); /* 0x4E3AE0 */
uint32_t *CC_THISCALL S4R_CErrorMessages_FindCode(uint32_t *code, const char *name); /* 0x4E3A20 */
uint32_t *CC_THISCALL S4R_CErrorMessages_CopyCode(uint32_t *destination, const uint32_t *source); /* 0x4E3AD0 (ret 4) */

#endif
