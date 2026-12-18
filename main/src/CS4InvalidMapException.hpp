/* CS4InvalidMapException.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The exception the game throws when a map file is invalid (RTTI name .?AVCS4InvalidMapException@@, vtable 0x5C1B88).
 * Its deleting destructor is 0x4041E0; the body 0x4041D0 stores the vtable and then tail-jumps to the base destructor in
 * the import slot 0x5C1068 (the same object pointer, no stack argument).
 */
#ifndef S4R_CS4INVALIDMAPEXCEPTION_HPP
#define S4R_CS4INVALIDMAPEXCEPTION_HPP

#include "msvc6.h"

class CS4InvalidMapException {
public:
    /* 0x4041D0 (thiscall, no stack argument): stores the vtable 0x5C1B88, then calls the base destructor (IAT 0x5C1068,
     * ecx = this). The base destructor is not in the game's code, so it is reached through the import slot. */
    void DtorBody();

    /* 0x4041E0 (vtable slot 0 of 0x5C1B88; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x404200 (thiscall, no arguments; ret 0): the base-part store of the vtable 0x5C1B88 (mov eax, ecx first, so eax is
     * this on return). Returns this. */
    void *SetVtableOnlyReturnThis();
};

void *CC_THISCALL S4R_CS4InvalidMapException_DeletingDestructor(CS4InvalidMapException *self, uint8_t flags); /* 0x4041E0 */
void *CC_THISCALL S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(CS4InvalidMapException *self); /* 0x404200 */

#endif
