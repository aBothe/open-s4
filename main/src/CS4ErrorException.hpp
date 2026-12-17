/* CS4ErrorException.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The exception the game throws on a fatal error (RTTI name .?AVCS4ErrorException@@, vtable 0x5DC0F0). Its deleting
 * destructor is 0x4E3B60. Its body only calls the base destructor, through the thunk 0x4E3B80 (a jump to the import slot
 * 0x5C1068); unlike CS4InvalidMapException, this destructor does not store the vtable.
 */
#ifndef S4R_CS4ERROREXCEPTION_HPP
#define S4R_CS4ERROREXCEPTION_HPP

#include "msvc6.h"

class CS4ErrorException {
public:
    /* 0x4E3B80 (thiscall, no stack argument): calls the base destructor (IAT 0x5C1068, ecx = this). */
    void DtorBody();

    /* 0x4E3B60 (vtable slot 0 of 0x5DC0F0; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};

void *CC_THISCALL S4R_CS4ErrorException_DeletingDestructor(CS4ErrorException *self, uint8_t flags); /* 0x4E3B60 */

#endif
