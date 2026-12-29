/*
 * CBBFileException.hpp - the type a catch clause names to catch BaseLib's file exception. The runtime matches a thrown object
 * by its decorated name, ".?AVCBBFileException@@", so this declaration has to stay in the global namespace.
 * The class itself, rebuilt, is engine::bbsupport::CBBFileException (the same layout).
 */
#ifndef S4R_THROWN_CBBFILEEXCEPTION_HPP
#define S4R_THROWN_CBBFILEEXCEPTION_HPP

#include <stddef.h>
#include <stdint.h>

class CBBFileException {
public:
    void *vtable;
    uint32_t cause;       /* +0x04 */
    char fileName[0x110]; /* +0x08 */
};

static_assert(sizeof(CBBFileException) == 0x118, "CBBFileException size");

#endif
