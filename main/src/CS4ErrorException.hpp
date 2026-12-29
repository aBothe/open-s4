/* CS4ErrorException.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The exception the game throws on a fatal error (RTTI name .?AVCS4ErrorException@@), derived from CBBException of
 * BB_Support.dll: the vptr and the error code.
 */
#ifndef S4R_CS4ERROREXCEPTION_HPP
#define S4R_CS4ERROREXCEPTION_HPP

#include "msvc6.h"

class CS4ErrorException final {
public:
    /* 0x4E3B30 (thiscall, one stack argument (a pointer to a dword); ret 4; returns this): copies the dword at source */
    explicit CS4ErrorException(const uint32_t *source) : errorCode(*source) {}

    /* virtual slot 0: the destructor, body 0x4E3B80 (the base destructor, IAT 0x5C1068), deleting destructor 0x4E3B60
     * (ret 4) */
    virtual ~CS4ErrorException();

    /* 0x4E3B90 (virtual slot 1, CBBException's message slot; thiscall, two stack arguments; ret 8): copies the text that
     * the global object at 0x654550 returns for the error code into buf, with a NUL. buf and size 0 return true at once.
     * Returns true. */
    virtual bool CopyTextTo(char *buf, uint32_t size);

    uint32_t errorCode;
};

static_assert(sizeof(CS4ErrorException) == 8, "CS4ErrorException");
static_assert(offsetof(CS4ErrorException, errorCode) == 4, "CS4ErrorException::errorCode");

void *CC_THISCALL S4R_CS4ErrorException_DeletingDestructor(CS4ErrorException *self, uint8_t flags); /* 0x4E3B60 */
void *CC_THISCALL S4R_CS4ErrorException_ConstructFrom(CS4ErrorException *self, const uint32_t *source); /* 0x4E3B30 (ret 4) */
bool CC_THISCALL S4R_CS4ErrorException_CopyTextTo(CS4ErrorException *self, char *buf, uint32_t size); /* 0x4E3B90 (slot 1, ret 8) */

#endif
