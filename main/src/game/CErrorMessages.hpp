/* game/CErrorMessages.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CERRORMESSAGES_HPP
#define S4R_CERRORMESSAGES_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"

/* CErrorMessages (RTTI vtable 0x5DC0E8): its code slot 0x4E3AF0 maps an error code to its message text.
 * The table of entries at 0x654544 (two dwords each: the text, then an auxiliary pointer) is read-only data. */
class CErrorMessages {
public:
    /* the dword at 0x7B8B44: counts the message names that the table does not know (the name is a guess from the use) */
    static uint32_t &Failures() { static uint32_t value{}; return value; } /* 0x7B8B44 */
    struct Entry {
        const char *text; /* +0x00 */
        const void *aux;  /* +0x04 */
    };

    /* 0x4E3AF0 (stdcall, ret 4): the code is read through the pointer argument; code 1 selects entry 1
     * (the missing CD), any other code selects entry 0 ("Unknown Error"). */
    __attribute__((noinline)) static const char *CC_STDCALL Text(const uint32_t *code);

    /* vtable slot 0 (Text; the callee is stdcall with one stack argument, the vtable call passes this in ecx; pointer in eax) */
    const char *CallText(const uint32_t *code)
    {
        S4R_COUNT_WRAPPER(CErrorMessages_Text);
        if (S4R_WRAPPER_VIRTUAL(CErrorMessages_Text))
            return reinterpret_cast<const char *(CC_THISCALL *)(void *, const uint32_t *)>(VFUNC(this, 0))(this, code);
        return Text(code);
    }

    /* 0x4E3AE0 (fastcall, the pointer in ecx; ret 0): the dword the pointer points to (the code that Text reads first) */
    static uint32_t CC_FASTCALL ReadCode(const uint32_t *code);

    static inline const uint32_t kVtable = 0x005DC0E8u;   /* CErrorMessages' vtable, stored at +0x00 */
    static void *Instance() { static const void *vtablePointer = nullptr; return &vtablePointer; } /* 0x007B8B3C: the global object the store at 0x4E3B20 writes (its owner is not named) */

    /* 0x4E3B20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();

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

/* hook entry (CErrorMessages.cpp): the original calling convention */
uint32_t CC_FASTCALL S4R_CErrorMessages_ReadCode(const uint32_t *code); /* 0x4E3AE0 */
uint32_t *CC_THISCALL S4R_CErrorMessages_FindCode(uint32_t *code, const char *name); /* 0x4E3A20 */
uint32_t *CC_THISCALL S4R_CErrorMessages_CopyCode(uint32_t *destination, const uint32_t *source); /* 0x4E3AD0 (ret 4) */

/* hook thunk of CErrorMessages::SetVtableOnly (0x4E3B20) */
void CC_CDECL S4R_CErrorMessages_SetVtableOnly();

#endif
