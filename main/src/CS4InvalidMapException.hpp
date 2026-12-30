/* CS4InvalidMapException.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The exception the game throws when a map file is invalid (RTTI name .?AVCS4InvalidMapException@@), derived from
 * CBBException of BB_Support.dll: the vptr and nothing else. A catch clause matches it by its decorated name, so it stays
 * in the global namespace.
 */
#ifndef S4R_CS4INVALIDMAPEXCEPTION_HPP
#define S4R_CS4INVALIDMAPEXCEPTION_HPP

#include "msvc6.h"
#include "thrown/CBBException.hpp"

class CS4InvalidMapException final : public CBBException {
public:
    /* virtual slot 0: the destructor, body 0x4041D0 (thiscall, no stack argument), deleting destructor 0x4041E0 (ret 4).
     * The body calls the base destructor (IAT 0x5C1068). Slot 1 is CBBException's (the original's slot jumps to the import
     * 0x5C106C). */
    ~CS4InvalidMapException() override;

    /* throws a new object as the original's throw sites do; does not return (not declared so: the callers keep their ret) */
    static void Throw();
};

static_assert(sizeof(CS4InvalidMapException) == 4, "CS4InvalidMapException is its vptr only");

void *CC_THISCALL S4R_CS4InvalidMapException_DeletingDestructor(CS4InvalidMapException *self, uint8_t flags); /* 0x4041E0 */
void *CC_THISCALL S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(CS4InvalidMapException *self); /* 0x404200 */

#endif
