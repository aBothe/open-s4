/* CS4InvalidMapException.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The exception the game throws when a map file is invalid (RTTI name .?AVCS4InvalidMapException@@), derived from
 * CBBException of BB_Support.dll: the vptr and nothing else. Its throw info is the game's (CBBException::ThrowInfo,
 * 0x60C650), which names 0x4041D0 as the destructor and 0x404210 as the copy constructor.
 */
#ifndef S4R_CS4INVALIDMAPEXCEPTION_HPP
#define S4R_CS4INVALIDMAPEXCEPTION_HPP

#include "msvc6.h"

class CS4InvalidMapException final {
public:
    /* virtual slot 0: the destructor, body 0x4041D0 (thiscall, no stack argument), deleting destructor 0x4041E0 (ret 4).
     * The body calls the base destructor (IAT 0x5C1068). */
    virtual ~CS4InvalidMapException();

    /* virtual slot 1 (thiscall, two stack arguments; ret 8): CBBException's (the original's slot jumps to the import
     * 0x5C106C; here the rebuilt CBBException::GetErrorMessage is called) */
    virtual bool GetErrorMessage(char *buffer, uint32_t size);

    /* throws a new object as the original's throw sites do; does not return (not declared so: the callers keep their ret) */
    static void Throw();
};

static_assert(sizeof(CS4InvalidMapException) == 4, "CS4InvalidMapException is its vptr only");

void *CC_THISCALL S4R_CS4InvalidMapException_DeletingDestructor(CS4InvalidMapException *self, uint8_t flags); /* 0x4041E0 */
void *CC_THISCALL S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(CS4InvalidMapException *self); /* 0x404200 */

#endif
