/*
 * CBBException.hpp - the base of the exceptions of the game (BB_Support.dll in the original, vtable 0x180051D0): the object is
 * its vtable pointer only. A catch clause matches it by its decorated name, ".?AVCBBException@@", so it stays in the global
 * namespace. Its vtable is also what the game's import of ??_7CBBException holds (engine::BBSupportImportSlots).
 */
#ifndef S4R_THROWN_CBBEXCEPTION_HPP
#define S4R_THROWN_CBBEXCEPTION_HPP

#include "msvc6.h"

class CBBException {
public:
    CBBException() = default;
    CBBException(const CBBException &) = default;
    virtual ~CBBException(); /* out of line: the derived destructors tail-jump here, as the original */

    /* slot 1. 0x1800169F: writes nothing and returns false */
    virtual bool GetErrorMessage(char *buffer, uint32_t size);

    /* objects the game deletes are on MSVCRT's heap, not on the heap of this DLL's C runtime */
    static void operator delete(void *block) { msvc6::OperatorDelete(block); }
};

static_assert(sizeof(CBBException) == 4, "CBBException is its vtable pointer");

#endif
