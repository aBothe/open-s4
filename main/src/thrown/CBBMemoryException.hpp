/*
 * CBBMemoryException.hpp - what the out-of-memory handler throws (engine::BBSupport::ActivateNewHandler; BB_Support.dll in the
 * original, vtable 0x180051DC, throw info 0x180055D0 with the catchable types CBBMemoryException and CBBException). A catch
 * clause matches it by name, so it stays in the global namespace.
 */
#ifndef S4R_THROWN_CBBMEMORYEXCEPTION_HPP
#define S4R_THROWN_CBBMEMORYEXCEPTION_HPP

#include "thrown/CBBException.hpp"

class CBBMemoryException : public CBBException {
public:
    /* slot 1. 0x180016B8: "Out of memory!", returns true */
    bool GetErrorMessage(char *buffer, uint32_t size) override;
};

static_assert(sizeof(CBBMemoryException) == 4, "CBBMemoryException is its vtable pointer");

#endif
